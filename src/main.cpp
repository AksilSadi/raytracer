#include "colour/colour.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "geometry/triangle.h"
#include "geometry/triangle_mesh.h"
#include "input/obj_loader.h"
#include "material/material.h"
#include "output/jpeg_saver.h"
#include "render/camera.h"
#include "scene/scene.h"

#include <iostream>
#include <memory>
#include <string>

int main() {
    Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 2);
    Scene scene(Vector(-1, 1, -1), Colour(0.35, 0.65, 0.95));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, Material(Colour(1, 0, 0))));
    scene.add(std::make_unique<Plane>(
        Vector(0, -5, 0), Vector(0, 1, 0), Material(Colour(0.8, 0.8, 0.8), 0.4)));
    scene.add(std::make_unique<Triangle>(
        Vector(4.5, -5, 7), Vector(5.8, 2, 7), Vector(7.4, -5, 7),
        Material(Colour(0.1, 0.75, 0.9))));
    scene.add(std::make_unique<TriangleMesh>(
        loadObj("examples/pyramid.obj", Material(Colour(0.95, 0.65, 0.15)))));
    Image image = camera.render(scene, 400, 300);
    std::string path = "image.jpg";
    JpegSaver saver;
    saver.save(image, path);

    std::cout << path << "\n";
    return 0;
}
