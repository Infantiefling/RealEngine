#include "PhysicsSystem.h"
#include "scene/Geometry2D.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

namespace real
{
    namespace
    {
        constexpr double fixedStep = 1.0/60.0;
        constexpr int maxSteps = 8, maxSubsteps = 32, solverPasses = 10;
        constexpr float contactTolerance = 0.001f;

        bool Finite(Vector2 v) { return std::isfinite(v.x) && std::isfinite(v.y); }

        RigidbodyComponent* Rigidbody(Scene& scene, EntityId id)
        {
            auto* entity = scene.FindEntity(id);
            if (!entity || !entity->IsActive() || !entity->HasComponent<RigidbodyComponent>()) return nullptr;
            return &entity->GetComponent<RigidbodyComponent>();
        }

        bool ValidMass(float mass) { return mass > 0 && std::isfinite(mass); }

        struct Body
        {
            EntityId id;
            TransformComponent& transform;
            RigidbodyComponent* rb;
            const BoxColliderComponent* collider;
            Rectangle bounds{};
            Vector2 target{};
            int depth = 0;
            bool movable = false;
            bool hasChildren = false;
            const RigidbodyComponent* carrier = nullptr;
            double inverseMass = 0;

            Vector2 Velocity() const
            {
                if (movable) return rb->velocity;
                return carrier ? carrier->velocity : Vector2{};
            }
        };

        Vector2 Origin(const Matrix& world) { return {world.m12,world.m13}; }

        void RefreshBounds(const Scene& scene, Body& body)
        {
            if (!body.collider) return;
            auto world = *scene.GetWorldTransform(body.id);
            body.bounds = Geometry2D::ColliderBounds(world,*body.collider);
        }

        // Минимальный сдвиг до одной из четырёх граней работает и при полном вложении AABB.
        bool ContactNormal(Rectangle a, Rectangle b, bool trigger, Vector2& normal, float& depth)
        {
            if (a.width<=0 || a.height<=0 || b.width<=0 || b.height<=0) return false;

            float right = a.x+a.width-b.x, left = b.x+b.width-a.x;
            float down = a.y+a.height-b.y, up = b.y+b.height-a.y;
            float x = std::min(left,right), y = std::min(up,down);

            if (trigger) return x>0 && y>0;
            if (std::min(x,y)<-contactTolerance || std::max(x,y)<=0) return false;

            depth = std::max(0.f,std::min(x,y));
            normal = x<y ? Vector2{right<=left ? 1.f : -1.f,0} : Vector2{0,down<=up ? 1.f : -1.f};
            return true;
        }

        void Shift(Scene& scene, Body& body, Vector2 delta, std::vector<Body>& bodies, const std::vector<Body*>& movers)
        {
            auto origin = Origin(*scene.GetWorldTransform(body.id));
            auto local = Geometry2D::ToParentSpace(scene,body.id,Vector2Add(origin,delta));
            if (!local || !Finite(*local)) return;

            // Коррекция родителя не должна сообщать скачок независимому движущемуся телу-потомку.
            if (body.hasChildren)
                for (auto* child : movers)
                    if (scene.IsDescendantOf(child->id,body.id))
                        child->target = Origin(*scene.GetWorldTransform(child->id));

            body.transform.position = *local;
            if (body.hasChildren)
                for (auto* child : movers)
                    if (scene.IsDescendantOf(child->id,body.id))
                    {
                        auto pos = Geometry2D::ToParentSpace(scene,child->id,child->target);
                        if (pos && Finite(*pos)) child->transform.position = *pos;
                    }

            RefreshBounds(scene,body);
            if (body.hasChildren)
                for (auto& other : bodies)
                    if (other.collider && scene.IsDescendantOf(other.id,body.id)) RefreshBounds(scene,other);
        }
    }

    PhysicsSystem::PhysicsSystem(Scene& runtime) : m_Scene(runtime)
    {
        for (auto id : runtime.GetEntities())
        {
            auto* entity = runtime.FindEntity(id);
            if (entity->HasComponent<RigidbodyComponent>()) entity->GetComponent<RigidbodyComponent>().isGrounded = false;
        }
    }

    bool PhysicsSystem::SetGravity(Vector2 gravity)
    {
        if (!Finite(gravity)) return false;
        m_Gravity = gravity;
        return true;
    }

    Vector2 PhysicsSystem::GetGravity() const { return m_Gravity; }

    const std::vector<PhysicsEvent>& PhysicsSystem::GetEvents() const { return m_Events; }

    bool PhysicsSystem::SetVelocity(EntityId id, Vector2 value)
    {
        auto* rb = Rigidbody(m_Scene,id);
        if (!rb || rb->bodyType==BodyType::Static || !Finite(value)) return false;
        rb->velocity = value;
        return true;
    }

    std::optional<Vector2> PhysicsSystem::GetVelocity(EntityId id) const
    {
        auto* rb = Rigidbody(m_Scene,id);
        if (!rb) return {};
        return rb->bodyType==BodyType::Static ? Vector2{} : rb->velocity;
    }

    bool PhysicsSystem::AddForce(EntityId id, Vector2 force)
    {
        auto* rb = Rigidbody(m_Scene,id);
        if (!rb || rb->bodyType!=BodyType::Dynamic || !ValidMass(rb->mass) || !Finite(force)) return false;
        auto sum = Vector2Add(m_Forces[id],force);
        if (!Finite(sum)) return false;
        m_Forces[id] = sum;
        return true;
    }

    bool PhysicsSystem::AddImpulse(EntityId id, Vector2 impulse)
    {
        auto* rb = Rigidbody(m_Scene,id);
        if (!rb || rb->bodyType!=BodyType::Dynamic || !ValidMass(rb->mass)) return false;
        return SetVelocity(id,{rb->velocity.x+impulse.x/rb->mass,rb->velocity.y+impulse.y/rb->mass});
    }

    bool PhysicsSystem::SetGravityScale(EntityId id, float scale)
    {
        auto* rb = Rigidbody(m_Scene,id);
        if (!rb || !std::isfinite(scale)) return false;
        rb->gravityScale = scale;
        return true;
    }

    bool PhysicsSystem::IsGrounded(EntityId id) const
    {
        auto* rb = Rigidbody(m_Scene,id);
        return rb && rb->bodyType==BodyType::Dynamic && rb->isGrounded;
    }

    void PhysicsSystem::Update(double deltaTime, const std::function<void(float)>& beforeStep,
        const std::function<void(std::span<const PhysicsEvent>)>& afterStep)
    {
        m_Events.clear();
        if (!std::isfinite(deltaTime) || deltaTime<=0) return;
        m_Accumulator += std::min(deltaTime,maxSteps*fixedStep);

        while (m_Accumulator+1e-12 >= fixedStep)
        {
            const float dt = static_cast<float>(fixedStep);
            if (beforeStep) beforeStep(dt);
            const auto firstEvent = m_Events.size();
            Step(dt);
            if (afterStep) afterStep(std::span<const PhysicsEvent>(m_Events).subspan(firstEvent));
            m_Accumulator = std::max(0.0,m_Accumulator-fixedStep);
        }
    }

    void PhysicsSystem::Step(float dt)
    {
        std::vector<Body> bodies;
        std::set<EntityId> ancestors;
        float minExtent = std::numeric_limits<float>::max(), maxSpeed = 0;

        for (auto id : m_Scene.GetEntities())
        {
            auto& entity = *m_Scene.FindEntity(id);
            auto* rb = entity.HasComponent<RigidbodyComponent>() ? &entity.GetComponent<RigidbodyComponent>() : nullptr;
            if (rb) rb->isGrounded = false;
            if (!entity.IsActive()) continue;

            auto* box = entity.HasComponent<BoxColliderComponent>() ? &entity.GetComponent<BoxColliderComponent>() : nullptr;
            if (box && (!box->enabled || !Finite(box->size) || box->size.x<=0 || box->size.y<=0)) box = nullptr;
            if (!box && !rb) continue;

            Body body{id,entity.GetComponent<TransformComponent>(),rb,box};
            for (auto p=m_Scene.GetParent(id); p; p=m_Scene.GetParent(*p))
            {
                ancestors.insert(*p);
                ++body.depth;
            }

            body.movable = rb && rb->bodyType!=BodyType::Static && Finite(rb->velocity) &&
                Geometry2D::ToParentSpace(m_Scene,id,{}).has_value();

            if (body.movable && rb->bodyType==BodyType::Dynamic)
            {
                body.movable = ValidMass(rb->mass) && std::isfinite(rb->gravityScale);
                if (body.movable)
                {
                    body.inverseMass = 1.0/rb->mass;

                    auto it = m_Forces.find(id);
                    Vector2 force = it==m_Forces.end() ? Vector2{} : it->second;
                    Vector2 next{float(rb->velocity.x+dt*(double(m_Gravity.x)*rb->gravityScale+force.x*body.inverseMass)),
                                 float(rb->velocity.y+dt*(double(m_Gravity.y)*rb->gravityScale+force.y*body.inverseMass))};
                    if (Finite(next)) rb->velocity = next;
                    else { body.movable = false; body.inverseMass = 0; }
                }
            }

            RefreshBounds(m_Scene,body);
            if (body.bounds.width>0 && body.bounds.height>0)
                minExtent = std::min({minExtent,body.bounds.width,body.bounds.height});
            auto v = body.Velocity();
            maxSpeed = std::max({maxSpeed,std::abs(v.x),std::abs(v.y)});
            bodies.push_back(body);
        }
        m_Forces.clear();

        std::vector<Body*> movers;
        for (auto& body : bodies)
        {
            body.hasChildren = ancestors.contains(body.id);
            if (body.movable) movers.push_back(&body);
        }

        std::stable_sort(movers.begin(),movers.end(),[](auto a,auto b){ return a->depth < b->depth; });

        // Коллайдеры с общим движущимся предком сохраняют взаимное положение.
        // Между собой они могут выдавать события триггеров, но не создают внутреннюю опору.
        std::map<EntityId,const RigidbodyComponent*> movingBodies;
        for (auto* mover : movers) movingBodies.emplace(mover->id,mover->rb);

        for (auto& body : bodies)
        {
            for (std::optional<EntityId> p=body.id; p; p=m_Scene.GetParent(*p))
            {
                auto it = movingBodies.find(*p);
                if (it != movingBodies.end()) { body.carrier=it->second; break; }
            }
        }

        auto count = static_cast<int>(std::clamp(std::ceil(4.0*maxSpeed*dt/minExtent),1.0,double(maxSubsteps)));
        float h = dt/count;
        Contacts contacts;

        for (int sub=0; sub<count; ++sub)
        {
            // Сначала фиксируем мировые цели всех тел, затем переносим родителей раньше детей.
            for (auto* b : movers)
                b->target = Vector2Add(Origin(*m_Scene.GetWorldTransform(b->id)),Vector2Scale(b->Velocity(),h));

            for (auto* b : movers)
            {
                auto local = Geometry2D::ToParentSpace(m_Scene,b->id,b->target);
                if (local && Finite(*local)) b->transform.position = *local;
            }

            for (auto& body : bodies) RefreshBounds(m_Scene,body);

            for (int pass=0; pass<solverPasses; ++pass)
            {
                bool changed = false;
                for (size_t i=0; i<bodies.size(); ++i)
                {
                    auto& a = bodies[i];
                    if (!a.collider) continue;
                    for (size_t j=i+1; j<bodies.size(); ++j)
                    {
                        auto& b = bodies[j];
                        if (!b.collider) continue;

                        bool trigger = a.collider->isTrigger || b.collider->isTrigger;
                        if (!trigger && a.carrier && a.carrier==b.carrier) continue;
                        Vector2 n{};
                        float depth = 0;
                        if (!ContactNormal(a.bounds,b.bounds,trigger,n,depth)) continue;

                        contacts[{a.id,b.id}] = {trigger,n};
                        double total = a.inverseMass+b.inverseMass;
                        if (trigger || total==0) continue;

                        float wa = static_cast<float>(a.inverseMass/total), wb = static_cast<float>(b.inverseMass/total);
                        if (depth>contactTolerance*0.1f)
                        {
                            if (wa) Shift(m_Scene,a,Vector2Scale(n,-depth*wa),bodies,movers);
                            if (wb) Shift(m_Scene,b,Vector2Scale(n, depth*wb),bodies,movers);
                            changed = true;
                        }

                        float approach = Vector2DotProduct(Vector2Subtract(a.Velocity(),b.Velocity()),n);
                        if (approach>0)
                        {
                            if (wa) a.rb->velocity = Vector2Subtract(a.Velocity(),Vector2Scale(n,approach*wa));
                            if (wb) b.rb->velocity = Vector2Add(b.Velocity(),Vector2Scale(n,approach*wb));
                            changed = true;
                        }
                    }
                }
                if (!changed) break;
            }
        }

        // Только контакт в конечной позе даёт опору. Прошедший за шаг триггер всё равно выдаёт событие.
        for (size_t i=0; i<bodies.size(); ++i)
        {
            auto& a=bodies[i];
            if (!a.collider || a.collider->isTrigger) continue;
            for (size_t j=i+1; j<bodies.size(); ++j)
            {
                auto& b=bodies[j];
                if (!b.collider || b.collider->isTrigger || (a.carrier && a.carrier==b.carrier)) continue;
                Vector2 n{};
                float depth=0;
                if (!ContactNormal(a.bounds,b.bounds,false,n,depth) ||
                    Vector2DotProduct(Vector2Subtract(b.Velocity(),a.Velocity()),n)>contactTolerance) continue;

                auto supports = [&](const Body& body, Vector2 towardSurface)
                {
                    if (!body.inverseMass) return false;
                    auto gravity = Vector2Scale(m_Gravity,body.rb->gravityScale);
                    // Без ускорения сохраняем привычную опору на пол.
                    if (gravity.x == 0 && gravity.y == 0) gravity = {0,1};
                    return Vector2DotProduct(gravity,towardSurface) > 0;
                };

                if (supports(a,n)) a.rb->isGrounded = true;
                if (supports(b,Vector2Negate(n))) b.rb->isGrounded = true;
            }
        }

        Publish(std::move(contacts));
    }

    void PhysicsSystem::Publish(Contacts contacts)
    {
        for (const auto& [pair,old] : m_Previous)
        {
            auto it = contacts.find(pair);
            if (it==contacts.end() || it->second.trigger!=old.trigger)
                m_Events.push_back({old.trigger ? PhysicsEventType::TriggerExit : PhysicsEventType::CollisionExit,
                    pair.first,pair.second,old.normal});
        }

        for (const auto& [pair,now] : contacts)
        {
            auto it=m_Previous.find(pair);
            bool stay=it!=m_Previous.end() && it->second.trigger==now.trigger;
            auto type=now.trigger ? (stay ? PhysicsEventType::TriggerStay : PhysicsEventType::TriggerEnter)
                                  : (stay ? PhysicsEventType::CollisionStay : PhysicsEventType::CollisionEnter);
            m_Events.push_back({type,pair.first,pair.second,now.normal});
        }

        m_Previous=std::move(contacts);
    }
}
