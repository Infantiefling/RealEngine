#include "RegisterRealDash.h"
#include "scripting/ScriptRegistry.h"
#include <algorithm>
#include <cmath>

namespace real
{
    namespace
    {
        constexpr float speed = 360, gravityScale = 4;
        // Поправка полунеявного Эйлера: один новый шаг повторяет два прежних.
        constexpr float launchCorrection = 980.f / 60;
        constexpr float jumpSpeed = 700 + launchCorrection, padSpeed = 980 + launchCorrection;
        constexpr float flashDuration = 0.07f;
        constexpr Color cyan{93,247,242,255}, gold{255,204,77,255}, ink{13,13,38,232};

        enum class Phase { Running, Dying, Complete };

        class Hazard final : public Script
        {
            void OnTriggerEnter(const ScriptContact& contact) override;
        };

        class RealDashPlayer final : public Script
        {
        public:
            void Die()
            {
                if (m_Phase != Phase::Running) return;
                Freeze(Phase::Dying);
                Context().Audio().PlaySoundEffect("realdash/crash.wav",0.48f);
            }

            void Finish()
            {
                if (m_Phase != Phase::Running) return;
                Freeze(Phase::Complete);
                Context().Audio().PlaySoundEffect("realdash/clear.wav",0.45f);
            }

            void Collect(EntityId coin)
            {
                if (m_Phase != Phase::Running || m_Coin) return;
                m_Coin = true;
                Context().Destroy(coin);
                Context().Audio().PlaySoundEffect("realdash/coin.wav",0.55f);
            }

            void Pad()
            {
                if (m_Phase != Phase::Running || m_Spider) return;
                Context().SetVelocity(Context().Self(),{speed,-padSpeed});
                Context().Audio().PlaySoundEffect("realdash/jump.wav",0.45f);
            }

            void SetMode(bool spider)
            {
                if (m_Phase != Phase::Running) return;
                m_Spider = spider;
                m_ModeHint = 1.65f;
                m_Gravity = 1;
                auto& ctx = Context();
                ctx.SetGravityScale(ctx.Self(),gravityScale);

                ctx.SetVelocity(ctx.Self(),{speed,0});
                if (auto* sprite = ctx.GetComponent<SpriteRendererComponent>(m_Skin))
                {
                    sprite->texturePath = spider ? "realdash/spider.png" : "realdash/cube.png";
                    sprite->flipY = false;
                    sprite->size = spider ? Vector2{32,24} : Vector2{26,26};
                }
                if (auto* transform = ctx.GetComponent<TransformComponent>(m_Skin)) transform->rotation = 0;

                ctx.Audio().PlaySoundEffect("realdash/shift.wav",0.4f);
            }

        private:
            Phase m_Phase = Phase::Running;
            bool m_Spider = false, m_Coin = false;
            int m_Gravity = 1;
            EntityId m_Skin = 0, m_Beam = 0, m_Finish = 0;
            float m_StartX = 0, m_DeathTime = 0, m_Flash = 0, m_ModeHint = 0;

            void Freeze(Phase phase)
            {
                m_Phase = phase;
                Context().SetVelocity(Context().Self(),{});
                Context().SetGravityScale(Context().Self(),0);
            }

            void OnStart() override
            {
                auto& ctx = Context();
                ctx.SetGravityScale(ctx.Self(),gravityScale);
                m_StartX = ctx.WorldPosition(ctx.Self()).value().x;
                for (auto id : ctx.Objects().GetChildren(ctx.Self()))

                    if (ctx.Find(id)->GetTag() == "DashSkin") m_Skin = id;
                auto finish = ctx.Objects().FindByTag("DashFinish");
                if (!finish.empty()) m_Finish = finish.front();

                m_Beam = ctx.Create("Phase trail");
                auto* beam = ctx.AddComponent<SpriteRendererComponent>(m_Beam);
                beam->texturePath = "realdash/trail.png";
                beam->visible = false;
                beam->layer = 3;
                ctx.Audio().PlayMusic("realdash/pulse.wav",0.32f);
            }

            void OnDestroy() override { Context().Destroy(m_Beam); }

            void Teleport()
            {
                auto& ctx = Context();
                const auto id = ctx.Self();
                auto query = ctx.Query();
                auto box = query.Bounds(id);
                if (!box) return;

                Vector2 direction{0,float(-m_Gravity)};
                auto hit = query.BoxCast(*box,direction,100000,id);
                if (!hit || hit->normal.y != -direction.y || hit->distance <= 0) return;

                const float dy = direction.y*hit->distance;
                box->y += dy;
                if (!query.Overlaps(*box,id).empty()) return;

                auto origin = ctx.WorldPosition(id).value();
                if (!ctx.Move(id,{0,dy})) return;

                m_Gravity = -m_Gravity;
                ctx.SetGravityScale(id,m_Gravity*gravityScale);
                ctx.SetVelocity(id,{speed,0});

                if (auto* sprite = ctx.GetComponent<SpriteRendererComponent>(m_Skin)) sprite->flipY = m_Gravity < 0;

                if (auto* beam = ctx.GetComponent<SpriteRendererComponent>(m_Beam))
                {
                    ctx.SetWorldPosition(m_Beam,{origin.x,origin.y + dy/2});
                    beam->size = {22,hit->distance};
                    m_Flash = flashDuration;
                    beam->visible = true;
                    beam->tint = WHITE;
                }

                ctx.Audio().PlaySoundEffect("realdash/shift.wav",0.5f);

                // Проверяем только место посадки, в том числе перед следующим движением по X.
                for (auto other : query.Overlaps(*box,id,false))
                    if (dynamic_cast<Hazard*>(ctx.FindScript(other))) Die();
            }

            void OnFixedUpdate(float dt) override
            {
                auto& ctx = Context();
                auto id = ctx.Self();
                const auto& input = ctx.Controls();
                const bool action = input.IsKeyPressed(KEY_SPACE) || input.IsKeyPressed(KEY_UP)
                    || input.IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

                if (m_Phase == Phase::Complete) { if (action) ctx.RestartScene(); return; }
                if (m_Phase == Phase::Dying)
                {
                    m_DeathTime += dt;
                    if (m_DeathTime >= 0.11f) ctx.RestartScene();
                    return;
                }

                m_ModeHint = std::max(0.f,m_ModeHint-dt);
                if (m_Flash > 0)
                {
                    m_Flash = std::max(0.f,m_Flash-dt);
                    if (auto* beam = ctx.GetComponent<SpriteRendererComponent>(m_Beam))
                    {
                        beam->visible = m_Flash > 0;
                        beam->tint.a = static_cast<unsigned char>(255*m_Flash/flashDuration);
                    }
                }

                auto velocity = ctx.GetVelocity(id);
                if (!velocity) return;
                velocity->x = speed;
                const bool grounded = ctx.IsGrounded(id);

                if (grounded && action && !m_Spider)
                {
                    velocity->y = -jumpSpeed;
                    ctx.Audio().PlaySoundEffect("realdash/jump.wav",0.45f);
                }
                ctx.SetVelocity(id,*velocity);

                if (!m_Spider)
                {
                    if (auto* t = ctx.GetComponent<TransformComponent>(m_Skin))
                        t->rotation = grounded ? 0.f : std::fmod(t->rotation+1000*dt,360.f);
                }
                else if (grounded && action) Teleport();
            }

            void OnCollisionEnter(const ScriptContact& contact) override
            {
                if (contact.normal.x > 0.5f) Die();
            }

            void OnDrawHud(const HudCanvas& hud) override
            {
                auto& ctx = Context();
                float x = ctx.WorldPosition(ctx.Self()).value().x;
                auto finish = ctx.WorldPosition(m_Finish);
                float progress = finish && finish->x > m_StartX ? std::clamp((x-m_StartX)/(finish->x-m_StartX),0.f,1.f) : 0;
                if (m_Phase == Phase::Complete) progress = 1;

                auto size = hud.Size();
                const float w = std::max(1.f,std::min(size.x-20,348.f));
                const float left = (size.x-w)/2;

                hud.Rect({left,8,w,40},ink);
                hud.Text({left+8,12},m_Spider ? "SPIDER" : "CUBE",14,cyan);
                hud.Text({left+w*0.29f,12},std::to_string(int(progress*100))+"%",14,WHITE);
                hud.Text({left+w*0.48f,12},m_Coin ? "COIN 1/1" : "COIN 0/1",14,gold);
                hud.Text({left+w*0.77f,12},"TRY "+std::to_string(ctx.RestartCount()+1),14,WHITE);
                hud.Progress({left+8,34,w-16,5},progress,{56,45,88,255},cyan);

                if (m_Phase == Phase::Complete)
                {
                    float y = size.y*0.5f-50;
                    hud.Rect({left,y,w,108},ink);
                    hud.Rect({left,y,4,108},gold);
                    hud.Text({left+16,y+12},"LEVEL COMPLETE",26,WHITE);
                    hud.Text({left+16,y+50},m_Coin ? "SECRET COIN   1 / 1" : "SECRET COIN   0 / 1",16,gold);
                    hud.Text({left+16,y+78},"SPACE / UP / CLICK   -   REPLAY",14,cyan);
                }
                else if (m_Phase == Phase::Dying) hud.Rect({0,0,size.x,size.y},{255,64,117,65});
                else if (m_ModeHint > 0)
                {
                    hud.Rect({left,size.y-38,w,30},ink);
                    hud.Text({left+10,size.y-32},m_Spider ? "SPIDER   /   TAP TO SWITCH SURFACES" : "CUBE   /   TAP TO JUMP",16,cyan);
                }
                else if (x-m_StartX < 290)
                {
                    hud.Rect({left,size.y-74,w,68},ink);
                    hud.Rect({left,size.y-74,4,68},cyan);
                    hud.Text({left+13,size.y-68},"REALDASH",24,WHITE);
                    hud.Text({left+13,size.y-34},"PHASE RELAY    /    SPACE, UP OR CLICK",14,cyan);
                }
            }
        };

        RealDashPlayer* Player(ScriptContext& ctx, EntityId other)
        {
            return dynamic_cast<RealDashPlayer*>(ctx.FindScript(other));
        }

        void Hazard::OnTriggerEnter(const ScriptContact& c)
        {
            if (auto* p = Player(Context(),c.other)) p->Die();
        }

        class JumpPad final : public Script
        {
            void OnTriggerEnter(const ScriptContact& c) override { if (auto* p = Player(Context(),c.other)) p->Pad(); }
        };

        class ModePortal final : public Script
        {
            void OnTriggerEnter(const ScriptContact& c) override
            {
                if (auto* p = Player(Context(),c.other)) p->SetMode(Context().Find(Context().Self())->GetTag() == "ToSpider");
            }
        };

        class SecretCoin final : public Script
        {
            void OnTriggerEnter(const ScriptContact& c) override { if (auto* p = Player(Context(),c.other)) p->Collect(Context().Self()); }
        };

        class LevelFinish final : public Script
        {
            void OnTriggerEnter(const ScriptContact& c) override { if (auto* p = Player(Context(),c.other)) p->Finish(); }
        };

        class CameraFollow final : public Script
        {
            EntityId m_Player = 0, m_DistanceLayer = 0;
            float m_Lead = 0, m_Y = 0, m_BackdropStart = 0, m_PlayerStart = 0;
            void OnStart() override
            {
                auto& ctx = Context();
                auto players = ctx.Objects().FindByTag("DashPlayer");
                if (players.empty()) return;
                m_Player = players.front();
                auto start = ctx.WorldPosition(ctx.Self()).value();
                m_PlayerStart = ctx.WorldPosition(m_Player).value().x;
                m_Lead = start.x-m_PlayerStart;
                m_Y = start.y;
                auto layers = ctx.Objects().FindByTag("DistantLayer");
                if (!layers.empty())
                {
                    m_DistanceLayer = layers.front();
                    m_BackdropStart = ctx.WorldPosition(m_DistanceLayer).value().x;
                }
            }

            void OnFixedUpdate(float) override
            {
                auto& ctx = Context();
                if (auto p = ctx.WorldPosition(m_Player))
                {
                    ctx.SetWorldPosition(ctx.Self(),{p->x+m_Lead,m_Y});
                    if (m_DistanceLayer) ctx.SetWorldPosition(m_DistanceLayer,{m_BackdropStart+(p->x-m_PlayerStart)*0.84f,0});
                }
            }
        };
    }

    void RegisterRealDashScripts(ScriptRegistry& registry)
    {
        registry.Register<RealDashPlayer>("RealDashPlayer");
        registry.Register<Hazard>("DashHazard");
        registry.Register<JumpPad>("DashJumpPad");
        registry.Register<ModePortal>("DashModePortal");
        registry.Register<SecretCoin>("DashSecretCoin");
        registry.Register<LevelFinish>("DashLevelFinish");
        registry.Register<CameraFollow>("DashCameraFollow");
    }
}
