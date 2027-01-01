#include "ui/studio/SceneManifest.h"

namespace ks
{

namespace
{
    std::vector<int> readInts (const juce::var& value)
    {
        std::vector<int> result;
        if (const auto* array = value.getArray())
            for (const auto& item : *array)
                result.push_back (static_cast<int> (item));
        return result;
    }

    std::optional<juce::Rectangle<int>> readRectangle (const juce::var& value)
    {
        const auto v = readInts (value);
        if (v.size() != 4 || v[2] <= 0 || v[3] <= 0)
            return std::nullopt;
        return juce::Rectangle<int> (v[0], v[1], v[2], v[3]);
    }
}

juce::StringArray SceneManifest::getPoses() const
{
    juce::StringArray poses { idlePose, recoveryPose };
    for (const auto& layer : layers)     poses.mergeArray (layer.poses);
    for (const auto& gesture : gestures) poses.addIfNotAlreadyThere (gesture.pose);
    poses.removeEmptyStrings();
    return poses;
}

std::optional<SceneManifest> SceneManifest::parse (const juce::String& json)
{
    const auto root = juce::JSON::parse (json);
    const auto size = readInts (root["size"]);
    const auto avatarArea = readRectangle (root["avatar"]["rect"]);

    if (size.size() != 2 || size[0] <= 0 || size[1] <= 0 || ! avatarArea)
        return std::nullopt;

    SceneManifest scene;
    scene.width = size[0];
    scene.height = size[1];
    scene.idlePose = root["avatar"]["idle"].toString();
    scene.recoveryPose = root["avatar"]["recovery"].toString();

    if (const auto* fronts = root["avatar"]["front"].getDynamicObject())
    {
        for (const auto& front : fronts->getProperties())
        {
            juce::Path outline;
            bool started = false; // Path::isEmpty() stays true until the first line.

            if (const auto* points = front.value.getArray())
                for (const auto& item : *points)
                    if (const auto point = readInts (item); point.size() == 2)
                    {
                        const auto position = juce::Point<int> (point[0], point[1]).toFloat();
                        started ? outline.lineTo (position) : outline.startNewSubPath (position);
                        started = true;
                    }

            outline.closeSubPath();
            scene.frontAreas[front.name.toString()] = outline;
        }
    }

    const auto animation = root["animation"];
    const auto readTime = [&] (const char* name, double& destination)
    {
        if (animation.hasProperty (name))
            destination = static_cast<double> (animation[name]);
    };
    readTime ("strikeMs", scene.strikeMs);
    readTime ("recoveryMs", scene.recoveryMs);
    readTime ("hitFlashMs", scene.flashMs);
    readTime ("bounceMs", scene.bounceMs);
    readTime ("alternateMs", scene.alternateMs);
    readTime ("sameTickMs", scene.sameTickMs);

    const auto* layers = root["layers"].getArray();
    const auto* rooms = root["rooms"].getArray();

    if (layers == nullptr || rooms == nullptr || rooms->isEmpty())
        return std::nullopt;

    for (const auto& item : *layers)
    {
        Layer layer;
        layer.id = item["id"].toString();
        layer.isAvatar = layer.id == "avatar";

        const auto area = layer.isAvatar ? avatarArea : readRectangle (item["rect"]);
        if (! area)
            return std::nullopt;

        layer.area = *area;
        if (const auto* list = item["pose"].getArray())
            for (const auto& pose : *list)
                layer.poses.add (pose.toString());
        else if (item.hasProperty ("pose"))
            layer.poses.add (item["pose"].toString());

        layer.notes = readInts (item["notes"]);
        layer.alternate = item["alternate"].toString();
        layer.alternateNotes = readInts (item["alternateNotes"]);

        if (const auto target = readInts (item["target"]); target.size() == 2)
            layer.target = juce::Point<int> (target[0], target[1]);

        if (item.hasProperty ("bounce"))
            layer.bounce = static_cast<int> (item["bounce"]);

        if (const auto* priorities = root["sameTickPriority"].getArray())
            if (const auto index = priorities->indexOf (juce::var (layer.id)); index >= 0)
                layer.priority = index;

        scene.layers.push_back (std::move (layer));
    }

    if (const auto* gestures = root["gestures"].getArray())
        for (const auto& item : *gestures)
            scene.gestures.push_back ({ item["pose"].toString(), readInts (item["notes"]) });

    for (const auto& item : *rooms)
        scene.rooms.push_back ({ item["id"].toString(), item["name"].toString() });

    return scene;
}

} // namespace ks
