#include <fstream>

#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementSystem.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include "Scene.h"
#include "ScrollingComponent.h"
#include "ScrollingSystem.h"
#include "InventoryComponent.h"


//Randomizer for scrolling speed
std::mt19937 rng(std::random_device{}());
std::uniform_int_distribution<int> dist(20, 35);
std::uniform_int_distribution<int> heightDist(-50, 50);


std::string gResourcePath = "../assets/";
#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent,        \
        ECSEngine::ScrollingComponent, ECSEngine::InventoryComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;

struct TileDef {
    ECSEngine::SpriteID sprite;
    ECSEngine::Rect bounds;
    float width;
    float height;
};

//new parallax variable added here to determine how fast which map should go to apply proper parallax
void LoadMap(Engine& engine, Scene& scene, const std::string& path, const std::string& file, float parallax = 1.0f) {
    std::ifstream in(path + file);
    if(!in){
        std::cerr << "Could not open map: " << path + file << "\n";
        return;
    }

    auto& sprites = engine.GetSpriteManager();
    auto& entities = scene.GetEntityManager();

    std::string word;
    int dictType;
    in >> word >> dictType;

    std::unordered_map<char, TileDef> dict;

    TileDef starDef;
    starDef.sprite = sprites.RegisterTexture(path + "spritesheet-tiles-default.png", ECSEngine::Rect{{640, 320}, 64, 64});
    starDef.bounds = ECSEngine::Rect{{0,0}, 64, 64};
    dict['s'] = starDef;

    std::string token;
    while(in >> token && token != "map"){
        char c  = token[0];
        std::string image;
        float sx, sy, sw, sh;
        in >> image >> sx >> sy >> sw >> sh;

        TileDef def;
        def.sprite = sprites.RegisterTexture(path + image, ECSEngine::Rect{{sx, sy}, sw, sh});
        def.width = sw;
        def.height = sh;
        def.bounds = ECSEngine::Rect{{0,0}, 0, 0};

        if(dictType == 2){
            float bx, by, bw, bh;
            in >> bx >> by >> bw >> bh;
            def.bounds = ECSEngine::Rect{{bx, by}, bw, bh};
        }
        dict[c] = def;
    }

    float originX, originY, tileW, tileH;
    int gridW, gridH;
    in >> word >> originX >> originY;
    in >> word >> tileW >> tileH;
    in >> word >> gridW >> gridH;

    for(int row = 0; row < gridH; ++row){
        std::string line;
        in >> line;
        for(int col = 0; col < static_cast<int>(line.size()); ++col){
            char c = line[col];
            float x = originX + col * tileW;
            float y = originY + row * tileH;

            if(c == 'S'){
                auto e = entities.CreateEntity("spawn");

                ECSEngine::LocationComponent loc;
                loc.loc.x = x;
                loc.loc.y = y;
                entities.AddComponent(e, loc);

                ECSEngine::SpawnComponent spawn;
                spawn.entityID = e;
                spawn.spawnType = "star";
                spawn.spawnTextureID = dict['s'].sprite;
                spawn.timeBetweenSpawns = 180;
                spawn.timeToNextSpawn = 0;
                spawn.totalSpawns = 12;
                entities.AddComponent(e, spawn);

                ECSEngine::SpriteComponent spriteComponent;
                spriteComponent.textureID = dict['S'].sprite;
                spriteComponent.bounds = dict['S'].bounds;
                spriteComponent.worldSpace = true;
                spriteComponent.parallax = parallax;
                entities.AddComponent(e, spriteComponent);
                continue;
            }

            auto it = dict.find(c);
            if(it == dict.end()){
                continue;
            }

            auto e = entities.CreateEntity("tile");

            ECSEngine::LocationComponent loc;
            loc.loc.x = x;
            loc.loc.y = y;
            entities.AddComponent(e, loc);

            ECSEngine::SpriteComponent spriteComponent;
            spriteComponent.textureID = it->second.sprite;
            spriteComponent.bounds = ECSEngine::Rect{{0,0}, it->second.width, it->second.height};
            spriteComponent.worldSpace = true;
            spriteComponent.parallax = parallax; 
            if (c == 'F'){
                auto other = dict.find('f');
                spriteComponent.idleFrames = {it->second.sprite, other->second.sprite};
            }
            entities.AddComponent(e, spriteComponent);

            if(dictType == 2){
                ECSEngine::CollisionComponent cc{};
                cc.staticEntity = 1;
                cc.collisionBox = ECSEngine::Rect{
                    {x + it->second.bounds.topLeft.x, y + it->second.bounds.topLeft.y},
                    it->second.bounds.width, it->second.bounds.height};
                if (c == 'x'){
                    cc.collisionBox = ECSEngine::Rect{
                        {x + it->second.bounds.topLeft.x, y + it->second.bounds.topLeft.y},
                        it->second.bounds.width, (it->second.bounds.height / 2.0f)};
                    cc.doesDamage = true;
                } else if (c == 'F') {
                    cc.isFlag = true;
                    cc.staticEntity = 0;
                } else if (c == 'O' || c == 'B' || c == 'P'){
                    cc.isGem = true;
                    cc.staticEntity = 0;
                }
                entities.AddComponent(e, cc);
            } else if (dictType == 3){
                ECSEngine::ScrollingComponent scrollComp{};
                scrollComp.scrollSpeed = dist(rng) / 10.0f;
                scrollComp.height = y;
                loc.loc.y = y + (static_cast<float>(heightDist(rng)));
                entities.AddComponent(e, scrollComp);
            }
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Engine test code
    Engine engine(1024, 768, "Test Engine");
    auto scene = engine.MakeScene();

    engine.GetWindowManager().GetWindow()->setFramerateLimit(60);
    //Framerate limit because I was going waaayyyy to fast too soon
    auto& sprites = engine.GetSpriteManager();
    auto& entities = scene->GetEntityManager();

    // Load sounds
    auto& sounds = engine.GetSoundManager();
    sounds.RegisterSound(gResourcePath + "footstep_grass_003.ogg", "slide");
    sounds.RegisterSound(gResourcePath + "sfx_jump.ogg", "jump");
    sounds.RegisterSound(gResourcePath + "sfx_gem.ogg", "coin");
    sounds.RegisterSound(gResourcePath + "footstep_snow_001.ogg", "land");

    // Load maps
    LoadMap(engine, *scene, gResourcePath, "sky.map", 0.1f);
    LoadMap(engine, *scene, gResourcePath, "clouds.map", 0.5f);
    LoadMap(engine, *scene, gResourcePath, "world.map");

    // Place player
    std::vector<ECSEngine::SpriteID> playerFrames;
    for(int i = 0; i< 8; i++){
        playerFrames.push_back(sprites.RegisterTexture(gResourcePath + "spritesheet-characters-default.png", ECSEngine::Rect{{0.0f, i*128.0f}, 128, 128}));
    }
    auto player = entities.CreateEntity("player");

    ECSEngine::LocationComponent playerLoc;
    playerLoc.loc.x = 700.0;
    playerLoc.loc.y = 100.0;
    entities.AddComponent(player, playerLoc);

    //create the sprite animation arrays here
    ECSEngine::SpriteComponent playerSprite;
    playerSprite.bounds = ECSEngine::Rect{{-32,-64}, 64, 64};
    playerSprite.worldSpace = true;
    playerSprite.textureID = playerFrames[0];
    playerSprite.idleFrames = {playerFrames[0], playerFrames[5]};  
    playerSprite.runFrames  = {playerFrames[1], playerFrames[2], playerFrames[3], playerFrames[2]};
    playerSprite.jumpFrames = {playerFrames[7]};
    playerSprite.fallFrames = {playerFrames[4]}; 
    entities.AddComponent(player, playerSprite);

    ECSEngine::MovementComponent playerMovement;
    playerMovement.velocity.x = 0;
    playerMovement.velocity.y = 0;
    entities.AddComponent(player, playerMovement);

    ECSEngine::Point2D gravityAccel;
    gravityAccel.x = 0;
    gravityAccel.y = 2;
    entities.AddComponent(player, ECSEngine::GravityComponent(gravityAccel));

    entities.AddComponent(player, ECSEngine::InputComponent(player));

    ECSEngine::CollisionComponent playerCollision{};
    playerCollision.collisionBox = ECSEngine::Rect{{playerLoc.loc.x, playerLoc.loc.y}, 64, 64};
    entities.AddComponent(player, playerCollision);

    ECSEngine::RespawnComponent playerRespawn{};
    playerRespawn.loc.x = 700.0;
    playerRespawn.loc.y = 100.0;
    entities.AddComponent(player, playerRespawn);

    ECSEngine::InventoryComponent playerInventory{};
    entities.AddComponent(player, playerInventory);


    //start particle construction here
    ECSEngine::SpriteID particleCanvas = sprites.RegisterTexture(
    gResourcePath + "spritesheet-tiles-default.png", ECSEngine::Rect{{0, 0}, 64, 64});

    auto makeEffects = [&entities](ECSEngine::SpriteID canvas, const std::string& shader, int count, float size){
    for(int i = 0; i < count; ++i){
        auto e = entities.CreateEntity("effect");

        ECSEngine::LocationComponent effectLoc{};
        entities.AddComponent(e, effectLoc);

        ECSEngine::SpriteComponent effectComp{};
        effectComp.textureID = canvas;
        effectComp.bounds = ECSEngine::Rect{{0, 0}, size, size};
        effectComp.worldSpace = true;
        effectComp.shaderName = shader;
        effectComp.visible = false;
        entities.AddComponent(e, effectComp);
    }
};

makeEffects(particleCanvas, "dust", 8, 96.0f);
makeEffects(particleCanvas, "sparkle", 4, 128.0f);

    // Setup score component
    auto scoreManager = entities.CreateEntity("scoreM");

    ECSEngine::ScoreComponent scoreComp{};
    for (int i = 0; i < 10; i++){
        ECSEngine::SpriteID number = sprites.RegisterTexture(gResourcePath + "spritesheet-tiles-default.png", ECSEngine::Rect{{832, 832 - 64 * i}, 64, 64});
        scoreComp.digitTextureID[i] = number;
    }

    for (int i = 0; i < 3; i++){
        auto score = entities.CreateEntity("score" + std::to_string(i));
        ECSEngine::LocationComponent scoreLoc{};
        scoreLoc.loc.x = static_cast<float>(128 - 64 * i);
        scoreLoc.loc.y = 0.0f;
        entities.AddComponent(score, scoreLoc);
        
        ECSEngine::SpriteComponent sprite{};
        sprite.worldSpace = false;
        sprite.bounds = ECSEngine::Rect{ECSEngine::Point2D(0,0), 64, 64};
        sprite.textureID = scoreComp.digitTextureID[0];
        entities.AddComponent(score, sprite);

        scoreComp.digitID[i] = score;
    }
    entities.AddComponent(scoreManager, scoreComp);

    // Setup Camera
    auto cameraEntity = entities.CreateEntity("camera");
    ECSEngine::CameraShake cameraShake{};
    entities.AddComponent(cameraEntity, cameraShake);

    ECSEngine::CameraComponent cameraComp;
    cameraComp.worldUnitsPerPixel = 1.0f;
    cameraComp.speed = 0.1f;
    cameraComp.position.x = 512.0f;
    cameraComp.position.y = 384.0f;
    cameraComp.hardExclusion = ECSEngine::Rect{{102.4f, 0.0f}, 819.2f, 768.0f};
    cameraComp.softExclusion = ECSEngine::Rect{{307.2f, 0.0f}, 409.6f, 768.0f};
    entities.AddComponent(cameraEntity, cameraComp);

    ECSEngine::CameraFollower follow;
    follow.entityID = player;
    entities.AddComponent(cameraEntity, follow);

    // Add all systems
    auto& sm = scene->GetSystemManager();
    auto& shaders = scene->GetShaderManager();
    shaders.RegisterShader(gResourcePath + "dust.frag", "dust");
    shaders.RegisterShader(gResourcePath + "sparkle.frag", "sparkle");
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScrollingSystem<COMPONENTS>>());

    engine.AddScene(scene);

    // End Main Gameplay Scene

    // Start Pause Scene
    auto pauseScene = engine.MakeScene();
    pauseScene->SetName("Pause Scene");

    auto& ent2 = pauseScene->GetEntityManager();
    ent2.AddComponent(ent2.CreateEntity("pause"), ECSEngine::InputComponent(ent2.CreateEntity("pause")));

    ECSEngine::SpriteID pauseSprite = sprites.RegisterTexture(gResourcePath + "menus.png", ECSEngine::Rect{{256, 0}, 256, 192});
    auto pauseSpriteEntity = ent2.CreateEntity("pauseSprite");

    ECSEngine::LocationComponent loc2;
    loc2.loc.x = 0;
    loc2.loc.y = 0;
    ent2.AddComponent(pauseSpriteEntity, loc2);

    ECSEngine::SpriteComponent spriteComponent2;
    spriteComponent2.textureID = pauseSprite;
    spriteComponent2.bounds = ECSEngine::Rect{{0,0}, 1024, 768};
    spriteComponent2.worldSpace = false;
    ent2.AddComponent(pauseSpriteEntity, spriteComponent2);

    auto& sys2 = pauseScene->GetSystemManager();
    sys2.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sys2.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    engine.LoadScene("Pause", pauseScene);
    // End Pause

    //Start wall
    auto wallScene = engine.MakeScene();
    wallScene->SetName("Wall Jump Scene");

    auto& ent3 = wallScene->GetEntityManager();
    ent3.AddComponent(ent3.CreateEntity("wall"), ECSEngine::InputComponent(ent3.CreateEntity("wall")));

    ECSEngine::SpriteID wallSprite = sprites.RegisterTexture(gResourcePath + "menus.png", ECSEngine::Rect{{0, 192}, 256, 192});
    auto wallSpriteEntity = ent3.CreateEntity("wallSprite");

    ECSEngine::LocationComponent loc3;
    loc3.loc.x = 0;
    loc3.loc.y = 0;
    ent3.AddComponent(wallSpriteEntity, loc3);

    ECSEngine::SpriteComponent spriteComponent3;
    spriteComponent3.textureID = wallSprite;
    spriteComponent3.bounds = ECSEngine::Rect{{0,0}, 1024, 768};
    spriteComponent3.worldSpace = false;
    ent3.AddComponent(wallSpriteEntity, spriteComponent3);

    auto& sys3 = wallScene->GetSystemManager();
    sys3.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sys3.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    engine.LoadScene("WallJump", wallScene);
    //End wall

    //Start dash
    auto dashScene = engine.MakeScene();
    dashScene->SetName("Dash Scene");

    auto& ent4 = dashScene->GetEntityManager();
    ent4.AddComponent(ent4.CreateEntity("wall"), ECSEngine::InputComponent(ent4.CreateEntity("wall")));

    ECSEngine::SpriteID dashSprite = sprites.RegisterTexture(gResourcePath + "menus.png", ECSEngine::Rect{{256, 192}, 256, 192});
    auto dashSpriteEntity = ent4.CreateEntity("wallSprite");

    ECSEngine::LocationComponent loc4;
    loc4.loc.x = 0;
    loc4.loc.y = 0;
    ent4.AddComponent(dashSpriteEntity, loc4);

    ECSEngine::SpriteComponent spriteComponent4;
    spriteComponent4.textureID = dashSprite;
    spriteComponent4.bounds = ECSEngine::Rect{{0,0}, 1024, 768};
    spriteComponent4.worldSpace = false;
    ent4.AddComponent(dashSpriteEntity, spriteComponent4);

    auto& sys4 = dashScene->GetSystemManager();
    sys4.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sys4.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    engine.LoadScene("Dash", dashScene);
    // End Dash Scene

    // Start Main Menu Scene
    auto menuScene = engine.MakeScene();
    menuScene->SetName("Main Menu Scene");

    auto& ent = menuScene->GetEntityManager();
    ent.AddComponent(ent.CreateEntity("menu"), ECSEngine::InputComponent(ent.CreateEntity("menu")));

    ECSEngine::SpriteID menuSprite = sprites.RegisterTexture(gResourcePath + "menus.png", ECSEngine::Rect{{0, 0}, 256, 192});
    auto menuSpriteEntity = ent.CreateEntity("menuSprite");

    ECSEngine::LocationComponent loc;
    loc.loc.x = 0;
    loc.loc.y = 0;
    ent.AddComponent(menuSpriteEntity, loc);

    ECSEngine::SpriteComponent spriteComponent;
    spriteComponent.textureID = menuSprite;
    spriteComponent.bounds = ECSEngine::Rect{{0,0}, 1024, 768};
    spriteComponent.worldSpace = false;
    ent.AddComponent(menuSpriteEntity, spriteComponent);

    auto& sys = menuScene->GetSystemManager();
    sys.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sys.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    engine.AddScene(menuScene);
    // End Main Menu Scene

    engine.Run();
    return 0;
}
