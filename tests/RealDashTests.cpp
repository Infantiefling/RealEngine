#include "RegisterRealDash.h"
#include "scene/SceneSession.h"
#include "serialization/SceneSerializer.h"
#include <iostream>
#include <stdexcept>
#include <cmath>

using namespace real;
namespace
{
    constexpr float tick = 1.f/60;
    #define CHECK(condition) do { if (!(condition)) throw std::runtime_error(std::string(__func__) + " line " + std::to_string(__LINE__) + ": " #condition); } while(false)
    Entity& Box(Scene& scene, float x, float y, Vector2 size)
    {
        auto& e = scene.CreateEntity();
        e.GetComponent<TransformComponent>().position = {x,y};
        e.AddComponent<BoxColliderComponent>().size = size;
        return e;
    }

    void Queries()
    {
        Scene scene;
        auto self = Box(scene,0,0,{4,4}).GetId();
        auto trigger = Box(scene,5,0,{2,2}).GetId();
        scene.FindEntity(trigger)->GetComponent<BoxColliderComponent>().isTrigger = true;
        Box(scene,7,0,{2,2}).SetActive(false);
        Box(scene,9,0,{2,2}).GetComponent<BoxColliderComponent>().enabled = false;
        Box(scene,22,0,{4,4});
        auto target = Box(scene,14,0,{4,4}).GetId();
        SpatialQuery q(scene);
        auto hit = q.Raycast({0,0},{3,0},40,self);
        CHECK(hit && hit->id == target && hit->distance == 12 && hit->normal.x == -1 && hit->point.x == 12);
        CHECK(q.Raycast({0,0},{3,0},40,self,false)->id == trigger);
        CHECK(!q.Raycast({0,0},{3,0},11,self));
        CHECK(!q.Raycast({0,0},{0,0},100,self));
        auto box = q.BoxCast({-2,-2,4,4},{1,0},10,self);
        CHECK(box && box->id == target && box->distance == 10);
        CHECK(!q.Raycast({0,3},{1,0},40,self));
        CHECK(q.BoxCast({-2,1,4,4},{1,0},40,self)->id == target);
        CHECK(q.Overlaps({8,-2,4,4},self).empty());
        CHECK(!q.Overlaps({9,-2,4,4},self).empty());
        CHECK(q.Raycast({0,0},{1,0},2)->distance == 0);
    }

    void Inverted()
    {
        Scene scene;
        auto id = Box(scene,0,0,{10,10}).GetId();
        scene.FindEntity(id)->AddComponent<RigidbodyComponent>();
        Box(scene,0,-40,{100,10});
        Box(scene,0,10,{100,10});
        PhysicsSystem p(scene);
        p.SetGravityScale(id,-1);
        p.Update(tick);
        CHECK(p.GetVelocity(id)->y < 0 && !p.IsGrounded(id));
        for (int i=0;i<60;i++) p.Update(tick);
        CHECK(p.IsGrounded(id) && std::abs(scene.GetWorldTransform(id)->m13+30)<0.01f);
        p.SetGravityScale(id,1);
        p.Update(tick);
        CHECK(!p.IsGrounded(id) && p.GetVelocity(id)->y > 0);
    }

    struct Lab
    {
        SceneSession session;
        EntityId runner, coin, skin;
        InputFrame input;
        explicit Lab(const std::filesystem::path& assets)
        {
            session.SetAssetRoot(assets);
            RegisterRealDashScripts(session.GetRegistry());
            auto& edit = session.GetEditScene();
            auto error = SceneSerializer::Load(edit,assets/"scenes/RealDash.scene.json");
            if (!error.empty()) throw std::runtime_error(error);
            runner = edit.FindByTag("DashPlayer").at(0);
            coin = edit.FindByTag("DashCoin").at(0);
            skin = edit.FindByTag("DashSkin").at(0);
            session.Start();
            input.focused = true;
        }

        float X() { return session.GetActiveScene().GetWorldTransform(runner)->m12; }

        float Y() { return session.GetActiveScene().GetWorldTransform(runner)->m13; }

        bool Spider() { return session.GetActiveScene().FindEntity(skin)->GetComponent<SpriteRendererComponent>().texturePath == "realdash/spider.png"; }

        void Step(int key = -1)
        {
            input.pressed.reset();
            if (key >= 0) input.pressed.set(key);
            session.Update(tick,input);
        }
    };

    void Route(const std::filesystem::path& assets, bool collect, int timingOffset = 0)
    {
        Lab lab(assets);
        std::vector<int> presses{342,782,1152,1479,2280,2540,2750};
        if (collect) presses.insert(presses.end(),{3110,3250});
        presses.insert(presses.end(),{3510,3740,3950,4160,4420,4982,5382,5920});
        size_t next = 0;
        int ticks = 0;
        bool sawCeiling = false, sawFloor = false;
        for (;ticks<1100;++ticks)
        {
            const float x = lab.X(), y = lab.Y();
            const bool spider = lab.Spider();
            bool action = next < presses.size() && x >= presses[next]+timingOffset;
            int key = -1;
            if (action)
            {
                constexpr int keys[]{KEY_SPACE, KEY_UP, InputFrame::keyCount+MOUSE_BUTTON_LEFT};
                key = keys[next++ % 3];
                lab.input.down.set(key);
            }
            lab.Step(key);
            if (lab.session.GetGeneration() != 1)
                throw std::runtime_error("Unexpected restart near x=" + std::to_string(x));
            if (spider && action)
            {
                CHECK(std::abs(lab.Y()-y) > 130);
                CHECK(lab.session.GetPhysics()->IsGrounded(lab.runner));
                sawCeiling |= lab.Y() < 0;
                sawFloor |= lab.Y() > 0;
                CHECK(lab.session.GetPhysics()->GetVelocity(lab.runner)->x == 360);
            }
            if (spider && !action && lab.Spider()) CHECK(std::abs(lab.Y()-y) < 1);
            if (x > 6200 && lab.session.GetPhysics()->GetVelocity(lab.runner)->x == 0) break;
        }
        CHECK(ticks >= 1000 && ticks < 1100 && next == presses.size() && sawCeiling && sawFloor);
        CHECK(!lab.Spider() && (lab.session.GetActiveScene().FindEntity(lab.coin) == nullptr) == collect);
        float finish = lab.X();
        for (int i=0;i<8;i++) lab.Step();
        CHECK(lab.X() == finish);
        lab.Step(KEY_UP);
        CHECK(lab.session.GetGeneration() == 2 && lab.X() == 0 && lab.session.GetActiveScene().FindEntity(lab.coin));
        lab.session.Stop();
        CHECK(lab.session.GetEditScene().FindEntity(lab.coin) && lab.session.GetEditScene().GetWorldTransform(lab.runner)->m12 == 0);
        std::cout << (collect ? "Coin" : "Main") << " route: " << ticks+1 << " ticks, offset " << timingOffset << "\n";
    }

    void Landing(const std::filesystem::path& assets)
    {
        Lab lab(assets);
        auto& scene = lab.session.GetActiveScene();
        auto& position = scene.FindEntity(lab.runner)->GetComponent<TransformComponent>().position;
        position = {2127,69};
        lab.Step();
        CHECK(lab.Spider());
        auto roof = scene.FindByName("Phase vault").at(0);
        auto& collider = scene.FindEntity(roof)->GetComponent<BoxColliderComponent>();
        collider.enabled = false;
        lab.Step(KEY_UP);
        CHECK(lab.Y() == 69 && lab.session.GetPhysics()->IsGrounded(lab.runner));
        collider.enabled = true;
        position.x = 3200;
        lab.Step();
        CHECK(!scene.FindEntity(lab.coin));
        position.x = 2630;
        lab.Step(KEY_SPACE);
        CHECK(lab.Y() < 0);
        for (int i=0;i<25 && lab.session.GetGeneration()==1;i++) lab.Step();
        CHECK(lab.session.GetGeneration()==2 && lab.session.GetActiveScene().FindEntity(lab.coin));
    }

    void JumpAndView(const std::filesystem::path& assets)
    {
        for (int fps : {30,60,120})
        {
            Lab lab(assets);
            lab.Step();
            const float launchY = lab.Y(), launchX = lab.X();
            for (int i = 0; i < fps/5; ++i)
            {
                lab.input.pressed.set(KEY_SPACE,i == 0);
                lab.session.Update(1.f/fps,lab.input);
            }
            // За 0.2 с игрок проходит тот же участок дуги, что раньше за 24 шага.
            float expectedY = launchY - 350*24*tick + 980*tick*tick*(24*25/2);
            CHECK(std::abs(lab.Y()-expectedY) < 0.01f);
            CHECK(std::abs(lab.X()-launchX-72) < 0.01f);
            auto& scene = lab.session.GetActiveScene();
            auto camera = scene.FindByName("Tracking camera").at(0);
            float zoom = scene.FindEntity(camera)->GetComponent<CameraComponent>().zoom;
            float lead = scene.GetWorldTransform(camera)->m12 - lab.X();
            for (int width : {480,720})
            {
                CHECK((width/(2*zoom) + lead)/360 > 1.1f);
                CHECK(width/(2*zoom) - lead > 100);
            }
        }
    }

    void Failures(const std::filesystem::path& assets)
    {
        Lab lab(assets);
        lab.Step(); lab.Step(KEY_UP);
        auto v = lab.session.GetPhysics()->GetVelocity(lab.runner).value();
        CHECK(v.x == 360 && v.y < -600);
        lab.Step(KEY_SPACE);
        CHECK(lab.session.GetPhysics()->GetVelocity(lab.runner)->y > v.y);
        for(int i=0;i<180 && lab.session.GetGeneration()==1;i++) lab.Step();
        CHECK(lab.session.GetGeneration() == 2);
        auto& scene = lab.session.GetActiveScene();
        auto& transform = scene.FindEntity(lab.runner)->GetComponent<TransformComponent>();
        transform.position = {1518,69};
        for(int i=0;i<40 && lab.session.GetGeneration()==2;i++) lab.Step();
        CHECK(lab.session.GetGeneration() == 3);
    }
}

int main(int argc, char** argv)
{
    try
    {
        CHECK(argc == 2);
        Queries(); Inverted(); JumpAndView(argv[1]); Failures(argv[1]); Landing(argv[1]);
        for (int offset : {-12,0,12}) { Route(argv[1],false,offset); Route(argv[1],true,offset); }
    }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
    return 0;
}
