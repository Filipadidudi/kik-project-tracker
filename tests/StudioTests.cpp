#include "plugin/PluginProcessor.h"
#include "ui/studio/StudioView.h"

namespace ks
{

struct StudioTests final : juce::UnitTest
{
    StudioTests() : UnitTest ("Studio", "KikSnare") {}

    static std::size_t layerIndex (const SceneManifest& scene, const juce::String& id)
    {
        for (std::size_t i = 0; i < scene.layers.size(); ++i)
            if (scene.layers[i].id == id)
                return i;
        jassertfalse;
        return 0;
    }

    void runTest() override
    {
        const juce::SharedResourcePointer<StudioAssets> assets;
        const auto& scene = assets->getScene();

        beginTest ("Every image named by scene.json exists");
        {
            expectEquals (static_cast<int> (scene.rooms.size()), 4);
            for (const auto& room : scene.rooms)      expect (assets->getRoom (room.id).isValid(), room.id);
            for (const auto& pose : scene.getPoses()) expect (assets->getPose (pose).isValid(), pose);
            for (const auto& layer : scene.layers)
            {
                if (! layer.isAvatar)              expect (assets->getSprite (layer.id).isValid(), layer.id);
                if (layer.alternate.isNotEmpty())  expect (assets->getSprite (layer.alternate).isValid(), layer.alternate);
            }
        }

        beginTest ("Every playable note moves the drummer, and no other does");
        for (int note = 0; note < 128; ++note)
        {
            StudioAnimator animator (scene);
            animator.hit (note, 1.0f, 1000.0);
            const auto moved = animator.getFrame (1010.0, 2).pose != scene.idlePose;
            expect (moved == targetForNote (note).has_value(), "note " + juce::String (note));
        }

        beginTest ("A hit strikes, recovers, then rests");
        {
            StudioAnimator animator (scene);
            const auto kick = layerIndex (scene, "kick"), snare = layerIndex (scene, "snare");
            animator.hit (36, 1.0f, 1000.0);
            expectEquals (animator.getFrame (1040.0, 2).pose, juce::String ("kick"));
            expectGreaterThan (animator.getFrame (1040.0, 2).layers[kick].offset, 0);
            expectGreaterThan (animator.getFrame (1040.0, 2).layers[kick].flashSize, 0);
            expectEquals (animator.getFrame (1040.0, 2).layers[snare].offset, 0);
            expectEquals (animator.getFrame (1100.0, 2).pose, juce::String ("ready"));
            expect (animator.getFrame (1400.0, 2) == StudioAnimator (scene).getFrame (0.0, 2));
        }

        beginTest ("The snare alternates hands, with the stick in front of the drum");
        {
            StudioAnimator animator (scene);
            animator.hit (38, 1.0f, 0.0);
            const auto first = animator.getFrame (20.0, 2).pose;
            animator.hit (38, 1.0f, 100.0);
            const auto second = animator.getFrame (120.0, 2).pose;
            expect (first != second);

            for (const auto& pose : { first, second })
            {
                const auto front = assets->getPoseFront (pose);
                int visible = 0;
                for (int y = 0; y < front.getHeight(); ++y)
                    for (int x = 0; x < front.getWidth(); ++x)
                        visible += front.getPixelAt (x, y).getAlpha() > 0 ? 1 : 0;

                expectGreaterThan (visible, 300, pose);
                expectLessThan (visible, front.getWidth() * front.getHeight() / 20, pose);
            }
        }

        beginTest ("On each tom, the stick shows in front of the drum");
        for (const auto& [note, pose] : { std::pair<int, const char*> { 41, "floor_tom" }, { 48, "rack_tom" } })
        {
            StudioAnimator animator (scene);
            animator.hit (note, 1.0f, 0.0);
            expectEquals (animator.getFrame (20.0, 2).pose, juce::String (pose));
            expect (assets->getPoseFront (pose).isValid(), pose);
        }

        beginTest ("An object in the drummer's hands leaves the floor, then comes back");
        for (const auto& [note, id] : { std::pair<int, const char*> { 54, "tambourine" }, { 63, "woodblock" }, { 58, "fx_pad" }, { 70, "shaker" } })
        {
            StudioAnimator animator (scene);
            const auto layer = layerIndex (scene, id);
            expect (! animator.getFrame (0.0, 2).layers[layer].isHeld, id);
            animator.hit (note, 1.0f, 1000.0);
            expect (animator.getFrame (1150.0, 2).layers[layer].isHeld, id);
            expect (! animator.getFrame (1201.0, 2).layers[layer].isHeld, id);
            // Another instrument takes the drummer's hands: the object is put down.
            animator.hit (note, 1.0f, 2000.0);
            animator.hit (38, 1.0f, 2100.0);
            expect (! animator.getFrame (2110.0, 2).layers[layer].isHeld, id);
        }

        beginTest ("Harder hits move more");
        {
            StudioAnimator soft (scene), hard (scene);
            const auto snare = layerIndex (scene, "snare");
            soft.hit (38, 0.3f, 0.0);
            hard.hit (38, 1.0f, 0.0);
            const auto a = soft.getFrame (45.0, 2).layers[snare], b = hard.getFrame (45.0, 2).layers[snare];
            expectGreaterThan (b.offset, a.offset);
            expectGreaterThan (b.flashSize, a.flashSize);
        }

        beginTest ("Simultaneous hits: one pose by priority, whatever the order, and all instruments react");
        for (const auto& order : { std::array<int, 3> { 36, 42, 49 }, std::array<int, 3> { 49, 42, 36 } })
        {
            StudioAnimator animator (scene);
            for (auto note : order) animator.hit (note, 1.0f, 500.0);
            const auto frame = animator.getFrame (540.0, 2);
            expectEquals (frame.pose, juce::String ("crash"));
            for (auto id : { "kick", "closed_hat", "crash" })
                expectGreaterThan (frame.layers[layerIndex (scene, id)].offset, 0, id);
        }

        beginTest ("The open hi-hat closes on a closed note, or by itself");
        {
            StudioAnimator animator (scene);
            const auto hat = layerIndex (scene, "closed_hat");
            animator.hit (46, 1.0f, 0.0);
            expect (animator.getFrame (100.0, 2).layers[hat].showAlternate);
            expect (! animator.getFrame (221.0, 2).layers[hat].showAlternate);
            animator.hit (42, 1.0f, 100.0);
            expect (! animator.getFrame (101.0, 2).layers[hat].showAlternate);
        }

        beginTest ("Clicking an instrument plays it, at any window size");
        for (const auto& size : { juce::Point<int> (812, 408), { 1500, 500 }, { 600, 700 } })
        {
            StudioView view;
            view.setSize (size.x, size.y);
            for (const auto& layer : scene.layers)
                if (layer.target)
                    expectEquals (view.getNoteAt (view.sceneToLocal (*layer.target)), layer.notes.front(), layer.id);
            expectEquals (view.getNoteAt (view.sceneToLocal ({ 380, 130 })), 39, "the drummer claps");
            expectEquals (view.getNoteAt (view.sceneToLocal ({ 5, 5 })), -1);
            expectEquals (view.getNoteAt ({ -50, -50 }), -1);
        }

        beginTest ("Nothing is redrawn while nothing moves");
        {
            StudioView view;
            view.setSize (812, 408);
            expect (view.updateFrame (1000.0));
            expect (! view.updateFrame (1016.0));
            view.hit (38, 1.0f, 1020.0);
            expect (view.updateFrame (1040.0));
            expect (view.updateFrame (2000.0));
            expect (! view.updateFrame (2016.0));
            expectEquals (view.setRoom ("garage"), juce::String ("garage"));
            expect (view.updateFrame (2032.0));
            expectEquals (view.setRoom ("does-not-exist"), scene.rooms.front().id);
        }

        beginTest ("Unusable scene files are rejected");
        for (auto text : { "", "{}", "not json", R"({"size":[0,0]})", R"({"size":[10,10],"avatar":{"rect":[0,0,1]},"layers":[],"rooms":[]})" })
            expect (! SceneManifest::parse (text).has_value());

        beginTest ("Drawing cost");
        {
            StudioView view;
            view.setSize (812, 408);
            constexpr int frames = 60;
            const auto start = juce::Time::getMillisecondCounterHiRes();
            for (int i = 0; i < frames; ++i) { view.hit (38, 1.0f, i * 200.0); view.updateFrame (i * 200.0 + 45.0); }
            logMessage ("One scene frame: " + juce::String ((juce::Time::getMillisecondCounterHiRes() - start) / frames, 2) + " ms");

            const auto loading = juce::Time::getMillisecondCounterHiRes();
            StudioAssets fresh;
            fresh.getRoom (scene.rooms.front().id);
            logMessage ("Loading the images: " + juce::String (juce::Time::getMillisecondCounterHiRes() - loading, 0) + " ms");
        }
    }
};

static StudioTests studioTests;

} // namespace ks
