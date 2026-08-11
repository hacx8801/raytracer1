#pragma once
#include "AbsLight.hpp"

using Eigen::Vector3f;

class PointLight : public AbsLight {
private:
  Vector3f lightPos;

public:
  PointLight(float xPos, float yPos, float zPos, float intensity)
      : lightPos{Vector3f(xPos, yPos, zPos)} {
    this->Il = intensity;
  }

  virtual Vector3f getLightDir(Vector3f viewDir, Vector3f surfaceNormal,
                               Vector3f shadingPoint) {
    // for a point light we just need to return the
    // position of the light without any representative
    // point calculation
    return lightPos - shadingPoint;
  }
};
