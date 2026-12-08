#include "render/camera.h"
#include "render/trace.h"

#include <stdexcept>

Camera::Camera(const Vector& eye, const Vector& screenCentre, double screenWidth)
    : _eye(eye), _screenCentre(screenCentre), _screenWidth(screenWidth) {}

Ray Camera::rayThroughPixel(int column, int row, int width, int height) const {
    double pixelSize = _screenWidth / width;
    double x = (column + 0.5 - width / 2.0) * pixelSize;
    double y = (height / 2.0 - row - 0.5) * pixelSize;
    Vector pixelCentre = _screenCentre + Vector(x, y, 0);
    return Ray(_eye, pixelCentre - _eye);
}

Image Camera::render(const Scene& scene, int width, int height) const {
    return renderTile(scene, width, height, 0, 0, width, height);
}

Image Camera::renderTile(const Scene& scene, int imageWidth, int imageHeight,
                         int tileX, int tileY, int tileWidth, int tileHeight) const {
    if (imageWidth <= 0 || imageHeight <= 0 || tileWidth <= 0 || tileHeight <= 0 ||
        tileX < 0 || tileY < 0 || tileX > imageWidth - tileWidth ||
        tileY > imageHeight - tileHeight) {
        throw std::invalid_argument("Tile must be a positive rectangle inside the image");
    }

    Image tile(tileWidth, tileHeight);
    for (int row = 0; row < tileHeight; ++row) {
        for (int column = 0; column < tileWidth; ++column) {
            const int imageColumn = tileX + column;
            const int imageRow = tileY + row;
            const Ray ray = rayThroughPixel(imageColumn, imageRow, imageWidth, imageHeight);
            tile.setPixel(column, row, trace(ray, scene));
        }
    }
    return tile;
}
