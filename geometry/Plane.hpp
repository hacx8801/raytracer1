#pragma once

#include <vector>

#include "Surface.hpp"
#include "Triangle.hpp"

// the idea is simple: the scene is the only surface main knows about
// and blindly casts rays into it. We add individual geometries to a scene and
// then put them in a list.
// For each ray cast into the scene, we check the intersection with each
// object stored internally and return the result from the closest one.
// plane reuses this idea to compose itself from two triangles
class Plane : public Surface {
private:
  std::vector<Surface *> sceneObjects;
  Triangle t1;
  Triangle t2;

  void addSurface(Surface *object) { sceneObjects.emplace_back(object); }

public:
  Plane(int phongExponent, Vector3f ambientColor, Vector3f diffuseColor,
        Vector3f specularColor, Vector3f mirrorColor, bool isGlass,
        Vector3f vertA, Vector3f vertB, Vector3f vertC, Vector3f vertD) {

    t1 = Triangle(phongExponent, ambientColor, diffuseColor, specularColor,
                  mirrorColor, isGlass, vertA, vertB, vertC);

    t2 = Triangle(phongExponent, ambientColor, diffuseColor, specularColor,
                  mirrorColor, isGlass, vertB, vertD, vertC);

    sceneObjects.emplace_back(&t1);
    sceneObjects.emplace_back(&t2);
  }

  virtual bool hit(Vector3f eyePos, Vector3f viewDirection, float tMin,
                   float tMax, HitRecord &rec) {
    bool wasHit = false;
    float smallestTSeen = tMax + 1;
    HitRecord smallestSeenRec;

    // iterate through all objects in scene
    for (Surface *su : sceneObjects) {
      HitRecord tmpRec;
      if (su->hit(eyePos, viewDirection, tMin, tMax, tmpRec)) {
        wasHit = true;
        if (tmpRec.tVal < smallestTSeen) {
          smallestTSeen = tmpRec.tVal;
          smallestSeenRec = tmpRec;
        }
      }
    }

    if (wasHit) {
      rec = smallestSeenRec;
      return true;
    }

    return false;
  }
};
