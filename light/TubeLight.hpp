#pragma once
#include <iostream>

#include "AbsLight.hpp"

using Eigen::Vector3f;

class TubeLight : public AbsLight {
private:
  // positions for the
  // two endpoints that define
  // the tube (line)
  Vector3f e0;
  Vector3f e1;

public:
  TubeLight(Vector3f e0, Vector3f e1, float intensity) {
    this->e0 = e0;
    this->e1 = e1;
    this->Il = intensity;
  }

  virtual Vector3f getLightDir(Vector3f viewDir, Vector3f surfaceNormal,
                               Vector3f shadingPoint) {
    // compute the position of the representative point on
    // the tube light using Brian Karis's method

    // vectors from the shading point to the endpoints of the segment
    Vector3f L0 = e0 - shadingPoint;
    Vector3f L1 = e1 - shadingPoint;

    // compute the difference between the vectors
    // to the endpoints
    Vector3f Ld = L1 - L0;

    // compute the reflection vector to the shading point
    // these vectors are already normalized before being passed in
    Vector3f r = -viewDir + 2 * (viewDir.dot(surfaceNormal) * surfaceNormal);
    r.normalize();

    // compute parameter t along the tube light
    float rDotLd = r.dot(Ld);
    float lenLd = Ld.norm();
    float t =
        (r.dot(L0) * rDotLd - L0.dot(Ld)) / (lenLd * lenLd - rDotLd * rDotLd);

    // It would be nice if his siggraph notes specified what
    // saturate meant for dumber readers
    t = std::min(1.0f, std::max(0.0f, t));

    // return the representative point along the tube (line) light
    return (L0 + t * Ld);
  }

  float getIns() { return Il; }
};