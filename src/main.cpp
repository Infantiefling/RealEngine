#include "core/Engine.h"
#include "RegisterPlatformer.h"
#include "RegisterRealDash.h"

int main()
{
    real::Engine engine;
    real::RegisterPlatformerScripts(engine.GetRegistry());
    real::RegisterRealDashScripts(engine.GetRegistry());
    engine.Run();

    return 0;
}
