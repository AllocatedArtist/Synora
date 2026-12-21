#include <SynoraEngine/core/Application.h>

#include <SynoraEngine/project/AssetManager.h>
#include <SynoraEngine/project/assets/MaterialData.h>

#include <SynoraEngine/scene/Scene.h>
#include <SynoraEngine/scene/SceneManager.h>

#include <SynoraEngine/scene/3d/Geometry.h>

#include <SynoraEngine/scene/components/Components.h>

#include <SynoraEngine/gfx/gl/GL.h>

class Demo : public SYN::ILayer {
  public:
    void onAttach() override {
        auto &app = SYN::Application::get();
        auto &ctx = app.getEngineContext();

        auto sceneManager =
            app.getLayer<SYN::SceneManager>(ctx.sceneManager).value();

        m_DefaultScene = sceneManager->createScene("DefaultScene");
        sceneManager->switchTo(m_DefaultScene);

        auto renderer =
            dynamic_cast<SYN::gfx::gl::Renderer *>(ctx.renderer.get());

        auto env =
            renderer
                ->getEnvironmentRefMut(SYN::gfx::gl::DEFAULT_ENVIRONMENT_NAME)
                .value();

        env->clearColor = glm::vec4(0.45, 0.45, 0.95, 1.0f);

        SYN::gfx::gl::DirectionalLight light;
        light.direction = glm::normalize(glm::vec3(1.0f, -1.0f, -0.5f));
        renderer->setDirectionalLight(light);

        auto &assetManager = ctx.projectConfig.assetManager;

        SYN::MaterialData redMaterial;
        redMaterial.tint = glm::vec4(0.95, 0.35, 0.35, 1.0f);
        SYN::UUID redMat = assetManager->add<SYN::MaterialData>(redMaterial);

        SYN::MaterialData blueMaterial;
        blueMaterial.tint = glm::vec4(0.35, 0.35, 0.95, 1.0f);
        SYN::UUID blueMat = assetManager->add<SYN::MaterialData>(blueMaterial);

        SYN::MaterialData greenMaterial;
        greenMaterial.tint = glm::vec4(0.35, 0.95, 0.35, 1.0f);
        SYN::UUID greenMat =
            assetManager->add<SYN::MaterialData>(greenMaterial);

        SYN::MaterialData yellowMaterial;
        yellowMaterial.tint = glm::vec4(0.95, 0.95, 0.35, 1.0f);
        SYN::UUID yellowMat =
            assetManager->add<SYN::MaterialData>(yellowMaterial);

        SYN::MaterialData purpleMaterial;
        purpleMaterial.tint = glm::vec4(0.95, 0.35, 0.95, 1.0f);
        SYN::UUID purpleMat =
            assetManager->add<SYN::MaterialData>(purpleMaterial);

        {
            auto scene = sceneManager->getSceneMut(m_DefaultScene);

            {
                auto cameraEntity = scene->createEntity("Camera");
                auto &cameraComp =
                    cameraEntity.addComponent<SYN::CameraComponent>();
                cameraComp.isPrimary = true;

                cameraEntity.addComponent<SYN::FlyCameraComponent>();

                auto &tc = cameraEntity.getComponent<SYN::TransformComponent>();
                tc.position.z = 5.0f;
                tc.position.y = 1.0f;
            }

            {
                auto planeEntity = scene->createEntity("Ground");

                auto planeData = SYN::Geometry::createPlane();

                SYN::AssetRef planeAsset = assetManager->acquire(
                    assetManager->add<SYN::ModelData>(planeData, "Plane"));

                planeEntity.addComponent<SYN::ModelComponent>(planeAsset);

                auto &tc = planeEntity.getComponent<SYN::TransformComponent>();
                tc.scale = glm::vec3(20.0f, 1.0f, 20.0f);
                tc.position.y = -0.1f;
            }

            {
                auto cubeEntity = scene->createEntity("Cube");

                auto cubeData = SYN::Geometry::createCube();

                SYN::AssetRef cubeAsset = assetManager->acquire(
                    assetManager->add<SYN::ModelData>(cubeData, "Cube"));

                cubeEntity.addComponent<SYN::ModelComponent>(cubeAsset);

                cubeEntity.addComponent<SYN::MaterialComponent>(
                    SYN::MaterialComponent::from(
                        assetManager->acquire(redMat)));

                auto &tc = cubeEntity.getComponent<SYN::TransformComponent>();
                tc.position.y = 1.3f;
            }

            {
                auto sphereEntity = scene->createEntity("sphere");

                auto sphereData = SYN::Geometry::createSphere(64, 64);

                SYN::AssetRef sphereAsset = assetManager->acquire(
                    assetManager->add<SYN::ModelData>(sphereData, "sphere"));

                sphereEntity.addComponent<SYN::ModelComponent>(sphereAsset);

                sphereEntity.addComponent<SYN::MaterialComponent>(
                    SYN::MaterialComponent::from(
                        assetManager->acquire(blueMat)));

                auto &tc = sphereEntity.getComponent<SYN::TransformComponent>();
                tc.position.x = 3.0f;
                tc.position.y = 1.3f;
            }

            {
                auto cylinderEntity = scene->createEntity("cylinder");

                auto cylinderData =
                    SYN::Geometry::createCylinder(1.0f, 2.0f, 64);

                SYN::AssetRef cylinderAsset =
                    assetManager->acquire(assetManager->add<SYN::ModelData>(
                        cylinderData, "cylinder"));

                cylinderEntity.addComponent<SYN::ModelComponent>(cylinderAsset);

                cylinderEntity.addComponent<SYN::MaterialComponent>(
                    SYN::MaterialComponent::from(
                        assetManager->acquire(greenMat)));

                auto &tc =
                    cylinderEntity.getComponent<SYN::TransformComponent>();
                tc.position.x = -3.0f;
                tc.position.y = 1.3f;
            }

            {
                auto coneEntity = scene->createEntity("cone");

                auto coneData = SYN::Geometry::createCone(1.0f, 2.0f, 64);

                SYN::AssetRef coneAsset = assetManager->acquire(
                    assetManager->add<SYN::ModelData>(coneData, "cone"));

                coneEntity.addComponent<SYN::ModelComponent>(coneAsset);

                coneEntity.addComponent<SYN::MaterialComponent>(
                    SYN::MaterialComponent::from(
                        assetManager->acquire(yellowMat)));

                auto &tc = coneEntity.getComponent<SYN::TransformComponent>();
                tc.position.x = 6.0f;
                tc.position.y = 1.3f;
            }

            {
                auto capsuleEntity = scene->createEntity("capsule");

                auto capsuleData =
                    SYN::Geometry::createCapsule(0.5f, 1.0f, 16, 16);

                SYN::AssetRef capsuleAsset = assetManager->acquire(
                    assetManager->add<SYN::ModelData>(capsuleData, "capsule"));

                capsuleEntity.addComponent<SYN::ModelComponent>(capsuleAsset);

                capsuleEntity.addComponent<SYN::MaterialComponent>(
                    SYN::MaterialComponent::from(
                        assetManager->acquire(purpleMat)));

                auto &tc =
                    capsuleEntity.getComponent<SYN::TransformComponent>();
                tc.position.x = -6.0f;
                tc.position.y = 1.3f;
            }
        }
    }

    void onUpdate(float dt) override {}

    void onFixedUpdate(float dt) override {}

    void onRender() override {
        auto &app = SYN::Application::get();
        auto &ctx = app.getEngineContext();
        ctx.debugDraw->grid(20);
        ctx.debugDraw->flush(ctx.renderer.get());
    }

  private:
    SYN::SceneHandle m_DefaultScene;
};

int main(void) {
    auto &app = SYN::Application::get();
    auto &ctx = app.getEngineContext();

    ctx.windowConfig = {"Procedural Shapes", 1080, 1080,
                        SYN::OpenGLConfig{4, 5}};

    app.init();

    auto demoHandle = app.addLayer<Demo>().value();
    app.order(SYN::Application::Phase::Lifecycle, ctx.sceneManager, demoHandle);

    app.run();
    app.shutdown();
}
