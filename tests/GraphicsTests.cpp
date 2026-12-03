#include "graphics/Renderer2D.h"
#include "raymath.h"
#include <stdexcept>
#include <cmath>
#include <fstream>
#include <chrono>
#include <iostream>

#define CHECK(condition) do { if (!(condition)) throw std::runtime_error(#condition); } while(false)

using namespace real;

static void CheckGeometry()
{
    Scene scene;
    auto& parent = scene.CreateEntity();
    auto& child = scene.CreateEntity();
    scene.SetParent(child.GetId(),parent.GetId());
    parent.GetComponent<TransformComponent>() = {{10,20},0,{2,1}};
    child.GetComponent<TransformComponent>().rotation = 45;
    child.AddComponent<SpriteRendererComponent>().size = {8,8};
    auto sprites = Renderer2D::Collect(scene);
    CHECK(sprites.size() == 1);
    CHECK(Renderer2D::Pick(sprites,{10,20}) == child.GetId());
    CHECK(!Renderer2D::Pick(sprites,{19,24}));
    auto quad = sprites.front().corners;
    CHECK(std::abs(Vector2DotProduct(Vector2Subtract(quad[1],quad[0]),Vector2Subtract(quad[3],quad[0]))) > 1);
    Vector2 lo=quad[0], hi=quad[0];
    for (auto corner : quad) { lo=Vector2Min(lo,corner); hi=Vector2Max(hi,corner); }
    for (auto outside : {Vector2{19,24}, Vector2{1,16}})
    {
        CHECK(CheckCollisionPointRec(outside,{lo.x,lo.y,hi.x-lo.x,hi.y-lo.y}));
        CHECK(!Renderer2D::Pick(sprites,outside));
    }

    CHECK(Renderer2D::Pick(sprites,{13,22}) == child.GetId());
    child.GetComponent<TransformComponent>().scale.x = -1;
    CHECK(Renderer2D::Pick(Renderer2D::Collect(scene),{13,22}) == child.GetId());
    auto local = Renderer2D::ToParentSpace(scene,child.GetId(),{16,24});
    CHECK(local && Vector2Distance(*local,{3,4}) < 0.001f);
    parent.AddComponent<SpriteRendererComponent>();
    CHECK(Renderer2D::Pick(Renderer2D::Collect(scene),{10,20}) == child.GetId());
    parent.GetComponent<SpriteRendererComponent>().layer = 1;
    CHECK(Renderer2D::Pick(Renderer2D::Collect(scene),{10,20}) == parent.GetId());
    parent.GetComponent<SpriteRendererComponent>().visible = false;
    child.SetActive(false);
    CHECK(Renderer2D::Collect(scene).empty());
    parent.GetComponent<TransformComponent>().scale.x = 0;
    CHECK(!Renderer2D::ToParentSpace(scene,child.GetId(),{}));
}

static void CheckPixels()
{
    namespace fs = std::filesystem;
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(64,64,"Graphics test");
    auto root = fs::temp_directory_path() / ("RealEngineGraphics-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(root));
    ResourceManager resources(root);
    auto image = GenImageColor(2,2,RED);
    ImageDrawPixel(&image,1,0,BLUE);
    ImageDrawPixel(&image,0,1,GREEN);
    ImageDrawPixel(&image,1,1,BLANK);
    CHECK(ExportImage(image,(root/"fixture.png").string().c_str()));
    CHECK(ExportImage(image,(root/"fixture.jpg").string().c_str()));
    ImageDrawPixel(&image,0,0,Color{255,255,255,128});
    CHECK(ExportImage(image,(root/"translucent.png").string().c_str()));
    UnloadImage(image);
    CHECK(resources.GetTexture("fixture.jpg").id);
    std::ofstream(root/"broken.png") << "invalid";
    CHECK(!resources.GetTexture("missing.png").id && !resources.GetTexture("broken.png").id);
    auto texture = resources.GetTexture("fixture.png");
    CHECK(texture.id && resources.GetTexture("./fixture.png").id == texture.id);
    auto nested = fs::path(u8"\u0421\u0446\u0435\u043d\u044b") / u8"\u0424\u043e\u043d" / u8"\u043b\u0435\u0441.png";
    fs::create_directories((root/nested).parent_path());
    fs::copy_file(root/"fixture.png",root/nested);
    auto utf8 = nested.generic_u8string();
    CHECK(resources.GetTexture(std::string(utf8.begin(),utf8.end())).id);
    Scene scene;
    auto& entity = scene.CreateEntity();
    auto& sprite = entity.AddComponent<SpriteRendererComponent>();
    entity.GetComponent<TransformComponent>().position = {16,16};
    auto target = LoadRenderTexture(32,32);
    auto pixel = [&] {
        BeginTextureMode(target);
        ClearBackground(BLACK);
        Renderer2D::Draw(scene,Renderer2D::Collect(scene),resources);
        EndTextureMode();
        auto result = LoadImageFromTexture(target.texture);
        auto color = GetImageColor(result,8,23);
        UnloadImage(result);
        return ColorToInt(color);
    };
    sprite.tint = YELLOW;
    CHECK(pixel() == ColorToInt(YELLOW));
    sprite.tint = WHITE;
    sprite.texturePath = "fixture.png";
    CHECK(pixel() == ColorToInt(RED));
    sprite.flipX = true;
    CHECK(pixel() == ColorToInt(BLUE));
    sprite.flipX = false;
    sprite.flipY = true;
    CHECK(pixel() == ColorToInt(GREEN));
    sprite.flipX = true;
    CHECK(pixel() == ColorToInt(BLACK));
    sprite.flipX = sprite.flipY = false;
    sprite.tint.a = 128;
    auto red = GetColor(pixel()).r;
    CHECK(red >= 114 && red <= 117);
    sprite.texturePath = "translucent.png";
    auto combined = GetColor(pixel());
    CHECK(combined.r >= 63 && combined.r <= 65);
    CHECK(combined.g == combined.r && combined.b == combined.r);
    sprite.texturePath.clear();
    auto fill = GetColor(pixel()).r;
    CHECK(fill >= 127 && fill <= 129);
    sprite.tint = WHITE;
    sprite.texturePath = "missing.png";
    CHECK(pixel() == ColorToInt(MAGENTA));
    UnloadRenderTexture(target);
    resources.Clear();
    CloseWindow();
    fs::remove(root/nested);
    fs::remove((root/nested).parent_path());
    fs::remove((root/nested).parent_path().parent_path());
    fs::remove(root/"fixture.png");
    fs::remove(root/"fixture.jpg");
    fs::remove(root/"broken.png");
    fs::remove(root/"translucent.png");
    fs::remove(root);
}

int main(int argc, char**)
{
    try
    {
        CheckGeometry();
        if (argc > 1) CheckPixels();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
