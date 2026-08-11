#pragma once

#include "../libs/Eigen/Dense"

using Eigen::Vector3f;

class AbsLight {
protected:
  float Il;

public:
  virtual Vector3f getLightDir(Vector3f viewDir, Vector3f surfaceNormal,
                               Vector3f shadingPoint) = 0;
  float getIns() { return Il; }
};