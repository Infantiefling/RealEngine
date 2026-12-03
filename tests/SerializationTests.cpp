#include "serialization/SceneSerializer.h"
#include "scene/SceneSession.h"
#include "raymath.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>

using namespace real;
namespace fs = std::filesystem;
using Json = nlohmann::json;
#define CHECK(c) do { if (!(c)) throw std::runtime_error(#c); } while (false)

static Json Read(const fs::path& path) { return Json::parse(std::ifstream(path)); }

static void Write(const fs::path& path, const Json& doc) { std::ofstream(path) << doc.dump(); }

static void CheckSerialization(const fs::path& folder)
{
    const fs::path path = folder/u8"\u0423\u0440\u043e\u0432\u0435\u043d\u044c.scene.json";
    Scene scene;
    CHECK(SceneSerializer::Save(scene,path).empty());
    CHECK(SceneSerializer::Load(scene,path).empty() && scene.GetEntities().empty());

    auto& root = scene.CreateEntity("\xD0\x9C\xD0\xB8\xD1\x80");
    auto& child = scene.CreateEntity("child");
    auto& leaf = scene.CreateEntity("leaf");
    root.SetTag(root.GetName());
    root.SetActive(false);
    root.GetComponent<TransformComponent>() = {{5,8},30,{3,1}};
    child.GetComponent<TransformComponent>() = {{2,3},-45,{2,2}};
    leaf.GetComponent<TransformComponent>().position = {6,1};
    CHECK(scene.SetParent(child.GetId(),root.GetId()));
    CHECK(scene.SetParent(leaf.GetId(),child.GetId()));
    const auto world = MatrixToFloatV(*scene.GetWorldTransform(leaf.GetId()));
    root.AddComponent<SpriteRendererComponent>() = {root.GetName()+"/missing.png",{17,31},{1,2,3,47},-8,false,true,true};
    root.AddComponent<BoxColliderComponent>() = {{9,8},{7,6},true,false};
    root.AddComponent<RigidbodyComponent>() = {BodyType::Kinematic,{1,-2},4,0.5f,true};
    root.AddComponent<CameraComponent>() = {2.5f,true};
    root.AddComponent<ScriptComponent>() = {"Patrol",false};
    CHECK(scene.DestroyEntity(scene.CreateEntity().GetId()));
    CHECK(SceneSerializer::Save(scene,path).empty());
    auto original = Read(path);
    CHECK(!original["entities"][0]["components"]["Rigidbody"].contains("isGrounded"));
    CHECK(original["entities"][0]["id"]==1 && original["lastEntityId"]==4);
    auto shuffled = original;
    std::reverse(shuffled["entities"].begin(),shuffled["entities"].end());
    Write(path,shuffled);
    Scene loaded;
    CHECK(SceneSerializer::Load(loaded,path).empty());
    CHECK(!loaded.FindEntity(1)->GetComponent<RigidbodyComponent>().isGrounded);
    CHECK(!loaded.FindEntity(3)->HasComponent<CameraComponent>());
    auto after = MatrixToFloatV(*loaded.GetWorldTransform(3));
    for (int i=0;i<16;++i) CHECK(std::abs(after.v[i]-world.v[i])<1e-5f);
    CHECK(SceneSerializer::Save(loaded,path).empty());
    CHECK(Read(path)==original);
    CHECK(loaded.CreateEntity().GetId()==5);

    constexpr EntityId large = 9007199254740993ULL;
    auto big = original;
    big["entities"][0]["id"] = large;
    big["entities"][1]["parent"] = large;
    big["lastEntityId"] = large+1;
    Write(path,big);
    CHECK(SceneSerializer::Load(loaded,path).empty());
    CHECK(loaded.FindEntity(large) && loaded.GetParent(2)==large);
    CHECK(SceneSerializer::Save(loaded,path).empty() && Read(path)["entities"][2]["id"]==large);
    CHECK(loaded.CreateEntity().GetId()==large+2);

    auto invalid = [&](auto mutate) {
        auto doc = original;
        mutate(doc);
        Write(path,doc);
        CHECK(!SceneSerializer::Load(loaded,path).empty());
        CHECK(loaded.GetLastId()==large+2 && loaded.GetParent(2)==large);
    };
    invalid([](Json& d){ d["entities"][2]["id"]=2; });
    invalid([](Json& d){ d["entities"][0]["parent"]=3; });
    invalid([](Json& d){ d["entities"][1]["parent"]=99; });
    invalid([](Json& d){ d["version"]=2; });
    invalid([](Json& d){ d["entities"][1]["id"]=1.25; });
    invalid([](Json& d){ d["lastEntityId"]=1; });
    invalid([](Json& d){ d["entities"][0].erase("tag"); });
    invalid([](Json& d){ d["entities"][0]["components"]["SpriteRenderer"]["tint"][2]=256; });
    invalid([](Json& d){ d["entities"][0]["components"]["Camera"]["zoom"]=-1; });
    invalid([](Json& d){ d["entities"][0]["active"]="true"; });
    std::ofstream(path) << "{";
    CHECK(!SceneSerializer::Load(loaded,path).empty() && loaded.FindEntity(large));
    CHECK(!SceneSerializer::Load(loaded,folder/"missing").empty() && loaded.FindEntity(large));
    Write(path,original);
    loaded.FindEntity(large)->GetComponent<CameraComponent>().zoom = 0;
    CHECK(!SceneSerializer::Save(loaded,path).empty() && Read(path)==original);
}

static void CheckSession()
{
    SceneSession session;
    auto& edit = session.GetEditScene();
    auto root = edit.CreateEntity("Original").GetId();
    auto child = edit.CreateEntity().GetId();
    CHECK(edit.SetParent(child,root));
    for (int i=0;i<3;++i)
    {
        session.Start();
        auto& runtime = session.GetActiveScene();
        CHECK(session.IsPlaying() && &runtime!=&edit && runtime.GetParent(child)==root);
        runtime.FindEntity(root)->SetName("Runtime");
        CHECK(runtime.DestroyEntity(child));
        CHECK(runtime.CreateEntity().GetId()==3);
        session.Start();
        CHECK(!runtime.FindEntity(child));
        session.Stop();
        CHECK(!session.IsPlaying() && &session.GetActiveScene()==&edit);
        CHECK(edit.GetParent(child)==root && edit.FindEntity(root)->GetName()=="Original" && edit.GetLastId()==2);
    }
}

int main()
{
    auto folder = fs::temp_directory_path()/("RealEngine-scene-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try
    {
        CHECK(fs::create_directory(folder));
        CheckSerialization(folder);
        CheckSession();
        fs::remove_all(folder);
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
