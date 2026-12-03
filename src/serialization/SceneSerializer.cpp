#include "SceneSerializer.h"
#include <nlohmann/json.hpp>
#include <chrono>
#include <climits>
#include <cmath>
#include <fstream>
#include <limits>

namespace real
{
    using Json = nlohmann::ordered_json;
    namespace fs = std::filesystem;

    static void Require(bool ok, const char* message)
    {
        if (!ok) throw std::runtime_error(message);
    }

    static EntityId Unsigned(const Json& j)
    {
        Require(j.is_number_unsigned(), "Expected unsigned integer");
        return j.get<EntityId>();
    }

    static int Int(const Json& j)
    {
        Require(j.is_number_integer(), "Expected integer");
        if (j.is_number_unsigned()) Require(Unsigned(j) <= INT_MAX, "Integer too large");
        auto v = j.get<std::int64_t>();
        Require(v >= INT_MIN && v <= INT_MAX, "Integer out of range");
        return static_cast<int>(v);
    }

    static float Number(const Json& j)
    {
        Require(j.is_number(), "Expected number");
        auto n = j.get<double>();
        Require(std::isfinite(n) && std::abs(n) <= std::numeric_limits<float>::max(), "Number out of range");
        return static_cast<float>(n);
    }

    static float Positive(const Json& j)
    {
        float n = Number(j);
        Require(n > 0, "Mass and camera zoom must be positive");
        return n;
    }

    static bool Bool(const Json& j) { return j.get<bool>(); }

    static std::string String(const Json& j) { return j.get<std::string>(); }

    static std::string Path(const Json& j)
    {
        auto text = String(j);
        Require(text.find('\0') == std::string::npos, "Invalid texture path");
        fs::path path(std::u8string(text.begin(),text.end()));
        path = path.lexically_normal();
        Require(!path.has_root_path() && (path.empty() || *path.begin() != ".."), "Texture path must be relative to assets");
        auto bytes = path.generic_u8string();
        return {bytes.begin(),bytes.end()};
    }

    static Json Encode(Vector2 v) { return {v.x,v.y}; }

    static Vector2 Vec(const Json& j)
    {
        Require(j.is_array() && j.size()==2,"Expected vector with two coordinates");
        return {Number(j[0]),Number(j[1])};
    }

    static Json Encode(Color c) { return {c.r,c.g,c.b,c.a}; }

    static Color Tint(const Json& j)
    {
        Require(j.is_array() && j.size()==4,"Expected RGBA");
        auto byte = [](const Json& n) {
            int v = Int(n);
            Require(v >= 0 && v <= 255,"Invalid color channel");
            return static_cast<unsigned char>(v);
        };
        return {byte(j[0]),byte(j[1]),byte(j[2]),byte(j[3])};
    }

    static Json Encode(BodyType type)
    {
        switch (type)
        {
        case BodyType::Static: return "Static";
        case BodyType::Dynamic: return "Dynamic";
        case BodyType::Kinematic: return "Kinematic";
        }
        throw std::runtime_error("Invalid body type");
    }

    static BodyType Body(const Json& j)
    {
        if (j=="Static") return BodyType::Static;
        if (j=="Dynamic") return BodyType::Dynamic;
        if (j=="Kinematic") return BodyType::Kinematic;
        throw std::runtime_error("Invalid body type");
    }

    static Json Encode(const TransformComponent& c)
    {
        return {{"position", Encode(c.position)},
                {"rotation", c.rotation},
                {"scale", Encode(c.scale)}};
    }

    static void Decode(const Json& j, TransformComponent& c)
    {
        c.position = Vec(j.at("position"));
        c.rotation = Number(j.at("rotation"));
        c.scale = Vec(j.at("scale"));
    }

    static Json Encode(const SpriteRendererComponent& c)
    {
        return {{"texturePath", Path(c.texturePath)},
                {"size", Encode(c.size)},
                {"tint", Encode(c.tint)},
                {"layer", c.layer},
                {"visible", c.visible},
                {"flipX", c.flipX},
                {"flipY", c.flipY}};
    }

    static void Decode(const Json& j, SpriteRendererComponent& c)
    {
        c.texturePath = Path(j.at("texturePath"));
        c.size = Vec(j.at("size"));
        c.tint = Tint(j.at("tint"));
        c.layer = Int(j.at("layer"));
        c.visible = Bool(j.at("visible"));
        c.flipX = Bool(j.at("flipX"));
        c.flipY = Bool(j.at("flipY"));
    }

    static Json Encode(const BoxColliderComponent& c)
    {
        return {{"size", Encode(c.size)},
                {"offset", Encode(c.offset)},
                {"isTrigger", c.isTrigger},
                {"enabled", c.enabled}};
    }

    static void Decode(const Json& j, BoxColliderComponent& c)
    {
        c.size = Vec(j.at("size"));
        Require(c.size.x > 0 && c.size.y > 0,"Collider dimensions must be positive");
        c.offset = Vec(j.at("offset"));
        c.isTrigger = Bool(j.at("isTrigger"));
        c.enabled = Bool(j.at("enabled"));
    }

    static Json Encode(const RigidbodyComponent& c)
    {
        return {{"bodyType", Encode(c.bodyType)},
                {"velocity", Encode(c.velocity)},
                {"mass", c.mass},
                {"gravityScale", c.gravityScale}};
    }

    static void Decode(const Json& j, RigidbodyComponent& c)
    {
        c.bodyType = Body(j.at("bodyType"));
        c.velocity = Vec(j.at("velocity"));
        c.mass = Positive(j.at("mass"));
        c.gravityScale = Number(j.at("gravityScale"));
    }

    static Json Encode(const CameraComponent& c)
    {
        return {{"zoom", c.zoom},
                {"isPrimary", c.isPrimary}};
    }

    static void Decode(const Json& j, CameraComponent& c)
    {
        c.zoom = Positive(j.at("zoom"));
        c.isPrimary = Bool(j.at("isPrimary"));
    }

    static Json Encode(const ScriptComponent& c)
    {
        return {{"scriptName", c.scriptName},
                {"enabled", c.enabled}};
    }

    static void Decode(const Json& j, ScriptComponent& c)
    {
        c.scriptName = String(j.at("scriptName"));
        c.enabled = Bool(j.at("enabled"));
    }

    template<class T>
    static void WriteComponent(Json& components, const Entity& entity, const char* name)
    {
        if (!entity.HasComponent<T>()) return;

        auto data = Encode(entity.GetComponent<T>());
        T checked{};
        Decode(data,checked);
        components[name] = std::move(data);
    }

    std::string SceneSerializer::Save(const Scene& scene, const fs::path& path)
    {
        fs::path tempDir;
        bool ownsTemp = false;
        try
        {
            Json document{{"version",1},{"lastEntityId",scene.GetLastId()},{"entities",Json::array()}};

            for (auto id : scene.GetEntities())
            {
                auto& entity = *scene.FindEntity(id);
                auto parent = scene.GetParent(id);
                Json components = Json::object();

                WriteComponent<TransformComponent>(components,entity,"Transform");
                WriteComponent<SpriteRendererComponent>(components,entity,"SpriteRenderer");
                WriteComponent<BoxColliderComponent>(components,entity,"BoxCollider");
                WriteComponent<RigidbodyComponent>(components,entity,"Rigidbody");
                WriteComponent<CameraComponent>(components,entity,"Camera");
                WriteComponent<ScriptComponent>(components,entity,"Script");

                document["entities"].push_back({{"id",id},{"name",entity.GetName()},{"tag",entity.GetTag()},
                    {"active",entity.IsActive()},{"parent",parent ? Json(*parent) : Json(nullptr)},{"components",std::move(components)}});
            }

            auto content = document.dump(2) + "\n";
            tempDir = path.parent_path() / (".scene-save-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
            ownsTemp = fs::create_directory(tempDir);
            Require(ownsTemp,"Cannot reserve temporary file");
            auto temp = tempDir / "scene.tmp";

            std::ofstream stream;
            stream.exceptions(std::ios::failbit | std::ios::badbit);
            stream.open(temp,std::ios::binary);
            stream << content;
            stream.close();

            fs::rename(temp,path);
            std::error_code ignored;
            fs::remove(tempDir,ignored);
            return {};
        }
        catch (const std::exception& e)
        {
            std::error_code ignored;
            if (ownsTemp) { fs::remove(tempDir/"scene.tmp",ignored); fs::remove(tempDir,ignored); }
            return e.what();
        }
    }

    std::string SceneSerializer::Load(Scene& scene, const fs::path& path)
    {
        try
        {
            std::ifstream stream(path,std::ios::binary);
            Require(stream.is_open(),"Cannot open scene file");

            auto doc = Json::parse(stream);
            Require(!stream.bad(),"Cannot read scene file");

            Require(Unsigned(doc.at("version"))==1,"Unsupported scene version");
            auto last = Unsigned(doc.at("lastEntityId"));
            auto& entries = doc.at("entities");
            Require(entries.is_array(),"Expected entities array");

            Scene restored;
            std::vector<std::pair<EntityId,EntityId>> links;
            for (auto& entry : entries)
            {
                auto id = Unsigned(entry.at("id"));
                auto& entity = restored.RestoreEntity(id,String(entry.at("name")));
                entity.SetTag(String(entry.at("tag")));
                entity.SetActive(Bool(entry.at("active")));

                auto& parent = entry.at("parent");
                if (!parent.is_null()) links.emplace_back(id,Unsigned(parent));

                auto& c = entry.at("components");
                Require(c.is_object(),"Expected component object");
                for (const auto& field : c.items())
                {
                    const auto& key = field.key();
                    Require(key=="Transform" || key=="SpriteRenderer" || key=="BoxCollider" ||
                        key=="Rigidbody" || key=="Camera" || key=="Script","Unknown component in version 1 scene");
                }

                Decode(c.at("Transform"),entity.GetComponent<TransformComponent>());
                if (c.contains("SpriteRenderer")) Decode(c.at("SpriteRenderer"),entity.AddComponent<SpriteRendererComponent>());
                if (c.contains("BoxCollider")) Decode(c.at("BoxCollider"),entity.AddComponent<BoxColliderComponent>());
                if (c.contains("Rigidbody")) Decode(c.at("Rigidbody"),entity.AddComponent<RigidbodyComponent>());
                if (c.contains("Camera")) Decode(c.at("Camera"),entity.AddComponent<CameraComponent>());
                if (c.contains("Script")) Decode(c.at("Script"),entity.AddComponent<ScriptComponent>());
            }

            Require(last >= restored.m_LastId,"Invalid entity ID watermark");
            restored.m_LastId = last;

            for (auto [child,parent] : links)
                Require(restored.SetParent(child,parent),"Invalid parent or hierarchy cycle");

            scene.Swap(restored);
            return {};
        }
        catch (const std::exception& e) { return e.what(); }
    }
}
