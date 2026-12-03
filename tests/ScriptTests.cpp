#include "scene/SceneSession.h"
#include "serialization/SceneSerializer.h"
#include "RegisterPlatformer.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace real;

namespace
{
    constexpr float tick = 1.0f / 60;
    #define CHECK(condition) do { if (!(condition)) throw std::runtime_error(std::string(__func__) + " line " + std::to_string(__LINE__) + ": " #condition); } while (false)

    std::vector<std::string> history;
    class Probe : public Script
    {
        int m_Frames = 0;
        void OnStart() override { history.push_back("start"); }

        void OnUpdate(float) override { history.push_back("frame" + std::to_string(++m_Frames)); }

        void OnFixedUpdate(float dt) override { CHECK(dt == tick); history.push_back("fixed"); }

        void OnDestroy() override { history.push_back("end"); }
    };

    class Fault : public Script
    {
        void OnUpdate(float) override { throw std::runtime_error("example failure"); }
    };

    Entity& Attach(Scene& scene, const char* type)
    {
        auto& entity = scene.CreateEntity();
        entity.AddComponent<ScriptComponent>().scriptName = type;
        return entity;
    }

    void RegistryAndLifetime()
    {
        SceneSession session;
        auto& registry = session.GetRegistry();
        CHECK(registry.Register<Probe>("Probe") && registry.Register<Fault>("Fault"));
        CHECK(!registry.Register<Fault>("Probe") && !registry.Register<Probe>(""));
        auto script = registry.Create("Probe");
        CHECK(dynamic_cast<Probe*>(script.get()) && !registry.Create("missing"));
        auto& original = Attach(session.GetEditScene(), "Probe");
        auto id = original.GetId();
        Attach(session.GetEditScene(), "Probe");
        history.clear();
        session.Start();
        session.Update(tick * 2);
        CHECK(history == (std::vector<std::string>{"start","start","frame1","frame1","fixed","fixed","fixed","fixed"}));
        auto& entity = *session.GetActiveScene().FindEntity(id);
        entity.SetActive(false);
        entity.GetComponent<ScriptComponent>().enabled = false;
        session.Update(0);
        CHECK(history.back() == "frame2" && history[8] == "end");
        entity.SetActive(true);
        session.Update(0);
        CHECK(history.size() == 11);
        entity.GetComponent<ScriptComponent>().enabled = true;
        session.Update(0);
        CHECK(history[11] == "start" && history[12] == "frame1");
        entity.GetComponent<ScriptComponent>().scriptName = "Fault";
        session.Update(0); session.Update(tick);
        auto messages = session.TakeMessages();
        CHECK(messages.size() == 1 && messages.front().find("Fault [" + std::to_string(id) + "] OnUpdate: example failure") != std::string::npos);
        entity.GetComponent<ScriptComponent>().scriptName = "missing";
        session.Update(tick); session.Update(tick);
        CHECK(session.TakeMessages().size() == 1 && entity.GetComponent<ScriptComponent>().scriptName == "missing");
        entity.RemoveComponent<ScriptComponent>();
        session.Update(0);
        entity.AddComponent<ScriptComponent>().scriptName = "Probe";
        session.Update(0);
        session.Stop(); session.Start(); session.Update(0);
        CHECK(history.back() == "frame1" && original.GetComponent<ScriptComponent>().scriptName == "Probe");
        session.Stop();
        CHECK(history.back() == "end");
    }

    class ApiProbe : public Script
    {
        void OnStart() override
        {
            auto& c = Context();
            auto parent = c.Self();
            auto id = c.Create("child");
            auto* e = c.Find(id);
            e->SetTag("new"); e->SetName("renamed");
            CHECK(c.Objects().FindByName("renamed").at(0) == id && c.Objects().FindByTag("new").at(0) == id);
            auto* transform = c.GetComponent<TransformComponent>(parent);
            transform->position = {12,6}; transform->rotation = 90; transform->scale = {2,3};
            CHECK(c.SetParent(id,parent) && c.Objects().GetParent(id) == parent);
            CHECK(c.Objects().GetChildren(parent).at(0) == id);
            CHECK(c.SetWorldPosition(id,{12,10}));
            CHECK(std::abs(c.GetComponent<TransformComponent>(id)->position.x - 2) < 0.001f);
            CHECK(c.Move(id,{3,0}) && std::abs(c.WorldPosition(id)->x - 15) < 0.001f);
            transform->scale.x = 0;
            CHECK(!c.SetWorldPosition(id,{1,1}));
            CHECK(c.RemoveParent(id));
            CHECK(!c.Find(0) && !c.HasComponent<CameraComponent>(id) && !c.GetComponent<CameraComponent>(0));
            CHECK(!c.AddComponent<CameraComponent>(0) && !c.RemoveComponent<CameraComponent>(0));
            auto* sprite = c.AddComponent<SpriteRendererComponent>(id);
            sprite->tint = {4,5,6,72}; sprite->layer = 5; sprite->visible = false;
            sprite->flipX = sprite->flipY = true; sprite->texturePath = "test.png";
            CHECK(c.HasComponent<SpriteRendererComponent>(id) && c.GetComponent<SpriteRendererComponent>(id)->tint.a == 72);
            CHECK(c.RemoveComponent<SpriteRendererComponent>(id) && !c.GetComponent<SpriteRendererComponent>(id));
            c.AddComponent<RigidbodyComponent>(id)->mass = 2;
            CHECK(c.SetGravityScale(id,0) && c.SetVelocity(id,{1,0}) && c.AddImpulse(id,{4,0}));
            CHECK(c.GetVelocity(id)->x == 3 && c.AddForce(id,{120,0}) && !c.IsGrounded(id));
            c.AddComponent<ScriptComponent>(id)->scriptName = "Probe";
        }
    };

    void ObjectApi()
    {
        SceneSession s;
        s.GetRegistry().Register<ApiProbe>("Api");
        s.GetRegistry().Register<Probe>("Probe");
        Attach(s.GetEditScene(), "Api");
        s.Start(); s.Update(tick);
        auto messages = s.TakeMessages();
        if (!messages.empty()) throw std::runtime_error(messages.front());
        auto id = s.GetActiveScene().FindByTag("new").at(0);
        CHECK(std::abs(s.GetPhysics()->GetVelocity(id)->x - 4) < 0.001f);
        s.Stop();
        CHECK(s.GetEditScene().FindByTag("new").empty());
    }

    struct Received { char event; EntityId self; ScriptContact contact; };
    std::vector<Received> received;
    class Listener : public Script
    {
        void Record(char event, const ScriptContact& c)
        {
            received.push_back({event,Context().Self(),c});
            if (event == 't' && Context().Find(Context().Self())->GetTag() == "remove") Context().Destroy(Context().Self());
        }

        void OnCollisionEnter(const ScriptContact& c) override { Record('c',c); }

        void OnCollisionStay(const ScriptContact& c) override { Record('s',c); }

        void OnCollisionExit(const ScriptContact& c) override { Record('x',c); }

        void OnTriggerEnter(const ScriptContact& c) override { Record('t',c); }

        void OnTriggerStay(const ScriptContact& c) override { Record('u',c); }

        void OnTriggerExit(const ScriptContact& c) override { Record('v',c); }
    };

    void Contacts(bool trigger, bool remove)
    {
        received.clear();
        SceneSession s;
        s.GetRegistry().Register<Listener>("listen");
        auto& a = Attach(s.GetEditScene(), "listen");
        auto& b = Attach(s.GetEditScene(), "listen");
        a.AddComponent<BoxColliderComponent>().isTrigger = trigger;
        b.AddComponent<BoxColliderComponent>();
        b.GetComponent<TransformComponent>().position.x = 24;
        if (remove) a.SetTag("remove");
        s.Start(); s.Update(2*tick);
        if (remove)
        {
            CHECK(received.size() == 3 && received[2].event == 'v');
            CHECK(!s.GetActiveScene().FindEntity(a.GetId()) && received[2].contact.other == a.GetId());
            return;
        }
        s.GetActiveScene().FindEntity(b.GetId())->GetComponent<TransformComponent>().position.x = 100;
        s.Update(tick);
        CHECK(received.size() == 6);
        const std::string order = trigger ? "ttuuvv" : "ccssxx";
        for (size_t i = 0; i < received.size(); ++i)
        {
            auto& r = received[i];
            CHECK(r.event == order[i] && r.self == (i%2 ? b.GetId() : a.GetId()));
            CHECK(r.contact.other == (i%2 ? a.GetId() : b.GetId()));
            CHECK(r.contact.normal.x == (trigger ? 0 : (i%2 ? -1 : 1)));
        }
    }

    class InputProbe : public Script
    {
        void Record(const char* phase)
        {
            const auto& input = Context().Controls();
            std::string state = phase;
            if (input.IsKeyDown(KEY_A)) state += "d";
            if (input.IsKeyPressed(KEY_A)) state += "p";
            if (input.IsKeyReleased(KEY_A)) state += "r";
            if (input.IsMouseButtonPressed(0)) state += "m";
            history.push_back(state);
        }

        void OnUpdate(float) override { Record("U"); }

        void OnFixedUpdate(float) override { Record("F"); }
    };

    void InputBuffer()
    {
        SceneSession s;
        s.GetRegistry().Register<InputProbe>("input");
        Attach(s.GetEditScene(),"input");
        s.Start(); history.clear();
        InputFrame frame;
        frame.focused = true;
        frame.pressed.set(KEY_A); frame.down.set(KEY_A); frame.pressed.set(InputFrame::keyCount);
        s.Update(tick/4,frame);
        frame.pressed.reset(); frame.down.reset(); frame.released.set(KEY_A);
        s.Update(2*tick,frame);
        CHECK(history == (std::vector<std::string>{"Udpm","Ur","Fprm","F"}));
        frame.released.reset(); frame.pressed.set(KEY_A);
        s.Update(0,frame); frame.focused = false; s.Update(tick,frame);
        CHECK(history.back() == "F");
    }

    class Transit : public Script
    {
        void OnUpdate(float) override
        {
            auto& c = Context();
            auto* e = c.Find(c.Self());
            auto tag = e->GetTag();
            e->SetTag("");
            if (tag == "load") c.LoadScene("scenes/ScriptLab.scene.json");
            if (tag == "invalid") c.LoadScene("scenes/no-such-level.scene.json");
            if (tag == "restart") c.RestartScene();
        }
    };

    void Level(const std::filesystem::path& assets)
    {
        SceneSession s;
        s.SetAssetRoot(assets);
        RegisterPlatformerScripts(s.GetRegistry());
        s.GetRegistry().Register<Transit>("transit");
        auto id = Attach(s.GetEditScene(),"transit").GetId();
        s.Start();
        auto& scene = s.GetActiveScene();
        scene.FindEntity(id)->SetTag("invalid"); s.Update(tick);
        CHECK(s.GetGeneration() == 1 && s.TakeMessages().size() == 1);
        scene.FindEntity(id)->SetTag("restart"); s.Update(tick);
        CHECK(s.GetGeneration() == 2);
        s.GetActiveScene().FindEntity(id)->SetTag("load"); s.Update(tick);
        CHECK(s.GetGeneration() == 3);
        auto& level = s.GetActiveScene();
        const auto player = level.FindByTag("Player").at(0);
        const auto token = level.FindByTag("Collectible").at(0);
        const auto patrol = level.FindByName("Patroller").at(0);
        const auto camera = level.FindByName("Follow Camera").at(0);
        CHECK(level.GetParent(camera) == player);
        InputFrame frame; frame.focused = true;
        for (int i = 0; i < 20; ++i) s.Update(tick,frame);
        CHECK(s.GetPhysics()->IsGrounded(player) && level.GetWorldTransform(patrol)->m12 > 330);
        // Проходим уровень только вводом: прыжок на ступень и прыжок через опасность.
        frame.down.set(KEY_D);
        for (int attempt = 0; attempt < 2; ++attempt)
        {
            bool jumpedAtStep = false, jumpedAtHazard = false;
            auto generation = s.GetGeneration();
            for (int i = 0; i < 240 && s.GetGeneration() == generation; ++i)
            {
                auto x = s.GetActiveScene().GetWorldTransform(player)->m12;
                frame.pressed.reset();
                if (!jumpedAtStep && s.GetPhysics()->IsGrounded(player))
                {
                    jumpedAtStep = true;
                    frame.pressed.set(KEY_SPACE);
                }
                if (attempt && !jumpedAtHazard && x >= 402)
                {
                    jumpedAtHazard = true;
                    frame.pressed.set(KEY_UP);
                }
                s.Update(tick,frame);
                if (s.GetGeneration() == generation && x > 140) CHECK(!s.GetActiveScene().FindEntity(token));
            }
            CHECK(s.GetGeneration() == generation + 1);
            auto messages = s.TakeMessages();
            CHECK(std::count(messages.begin(),messages.end(),"Items collected: 1") == 1);
            if (attempt == 0)
            {
                CHECK(s.GetActiveScene().FindEntity(token));
                CHECK(s.GetActiveScene().GetWorldTransform(player)->m12 == 0);
                CHECK(s.GetActiveScene().GetWorldTransform(patrol)->m12 == 330);
                CHECK(std::count(messages.begin(),messages.end(),"Hazard reached. Restarting level.") == 1);
                for (int i = 0; i < 20; ++i) s.Update(tick);
            }
            else
            {
                CHECK(s.GetActiveScene().FindByName("Heavy Box").size() == 1);
                CHECK(std::count(messages.begin(),messages.end(),"Level complete!") == 1);
            }
        }
        s.Stop(); s.Start();
        CHECK(s.GetActiveScene().GetEntities().size() == 1 && s.GetEditScene().FindEntity(id)->GetTag().empty());
        s.Stop();
        CHECK(SceneSerializer::Load(s.GetEditScene(), assets / "scenes/ScriptLab.scene.json").empty());
        s.Start();
        s.GetActiveScene().FindEntity(player)->GetComponent<TransformComponent>().position = {98,55};
        s.Update(tick);
        CHECK(!s.GetActiveScene().FindEntity(token));
        s.Stop();
        CHECK(s.GetEditScene().FindEntity(token) && s.GetEditScene().GetWorldTransform(player)->m12 == 0);
        s.Start();
        CHECK(s.GetActiveScene().FindEntity(token) && s.GetActiveScene().GetWorldTransform(patrol)->m12 == 330);
    }
}

int main(int argc, char** argv)
{
    try
    {
        CHECK(argc == 2);
        RegistryAndLifetime(); ObjectApi();
        Contacts(false,false); Contacts(true,false); Contacts(true,true);
        InputBuffer(); Level(argv[1]);
    }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
    return 0;
}
