#include "ui/studio/StudioAssets.h"

#include "StudioAvatarData.h"
#include "StudioKitData.h"
#include "StudioRoomData.h"
#include "StudioSceneData.h"

namespace ks
{

namespace
{
    using Lookup = const char* (*) (const char*, int&);

    juce::Image decode (Lookup lookup, const juce::String& id)
    {
        int size = 0;
        const auto* data = lookup ((id + "_png").toRawUTF8(), size);
        return data != nullptr ? juce::ImageFileFormat::loadFrom (data, static_cast<size_t> (size)) : juce::Image();
    }

    /** Nearest-neighbour resize that also removes the soft edges of the source
        files: every pixel ends up fully opaque or fully transparent. */
    juce::Image resizePixelArt (const juce::Image& source, int width, int height)
    {
        if (source.isNull())
            return {};

        juce::Image result (juce::Image::ARGB, width, height, true, juce::SoftwareImageType());
        const juce::Image::BitmapData in (source, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData out (result, juce::Image::BitmapData::writeOnly);

        for (int y = 0; y < height; ++y)
        {
            const auto sourceY = (2 * y + 1) * in.height / (2 * height);

            for (int x = 0; x < width; ++x)
            {
                const auto colour = in.getPixelColour ((2 * x + 1) * in.width / (2 * width), sourceY);

                if (colour.getAlpha() >= 128)
                    out.setPixelColour (x, y, colour.withAlpha (1.0f));
            }
        }

        return result;
    }

    /** Keeps only the pixels inside an outline given in scene units. */
    juce::Image cutOut (const juce::Image& source, const juce::Path& outline, juce::Point<int> origin)
    {
        auto result = source.createCopy();
        juce::Image::BitmapData pixels (result, juce::Image::BitmapData::readWrite);

        for (int y = 0; y < pixels.height; ++y)
            for (int x = 0; x < pixels.width; ++x)
                if (! outline.contains ((juce::Point<int> (x, y).toFloat() + juce::Point<float> (0.5f, 0.5f)) / static_cast<float> (StudioAssets::scale)
                                        + origin.toFloat()))
                    pixels.setPixelColour (x, y, juce::Colours::transparentBlack);

        return result;
    }

    juce::Image find (const std::map<juce::String, juce::Image>& images, const juce::String& id)
    {
        const auto found = images.find (id);
        return found != images.end() ? found->second : juce::Image();
    }
}

StudioAssets::StudioAssets()
{
    auto parsed = SceneManifest::parse (juce::String::fromUTF8 (StudioSceneData::scene_json, StudioSceneData::scene_jsonSize));
    jassert (parsed.has_value()); // scene.json is checked by the tests.

    if (! parsed)
        return;

    scene = std::move (*parsed);

    for (const auto& layer : scene.layers)
    {
        const auto width = layer.area.getWidth() * scale, height = layer.area.getHeight() * scale;

        if (layer.isAvatar)
        {
            for (const auto& pose : scene.getPoses())
                poses[pose] = resizePixelArt (decode (StudioAvatarData::getNamedResource, pose), width, height);

            for (const auto& [pose, outline] : scene.frontAreas)
                if (const auto image = getPose (pose); image.isValid())
                    poseFronts[pose] = cutOut (image, outline, layer.area.getPosition());

            continue;
        }

        sprites[layer.id] = resizePixelArt (decode (StudioKitData::getNamedResource, layer.id), width, height);

        if (layer.alternate.isNotEmpty())
            sprites[layer.alternate] = resizePixelArt (decode (StudioKitData::getNamedResource, layer.alternate), width, height);
    }
}

juce::Image StudioAssets::getPose (const juce::String& pose) const { return find (poses, pose); }
juce::Image StudioAssets::getPoseFront (const juce::String& pose) const { return find (poseFronts, pose); }
juce::Image StudioAssets::getSprite (const juce::String& id) const { return find (sprites, id); }

juce::Image StudioAssets::getRoom (const juce::String& id)
{
    auto& room = rooms[id];

    if (room.isNull())
        room = resizePixelArt (decode (StudioRoomData::getNamedResource, id), scene.width * scale, scene.height * scale);

    return room;
}

} // namespace ks
