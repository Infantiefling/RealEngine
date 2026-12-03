#include "core/Engine.h"
#include "RegisterPlatformer.h"

int main()
{
    real::Engine engine;
    real::RegisterPlatformerScripts(engine.GetRegistry());
    engine.Run();

    return 0;
}
