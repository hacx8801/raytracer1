#pragma once

#include <vector>

#include "Sphere.hpp"
#include "Surface.hpp"
#include "Triangle.hpp"

// the idea is simple: the scene is the only surface main knows about
// and blindly casts rays into it. We add individual geometries to a scene and
// then put them in a list.
// For each ray cast into the scene, we check the intersection with each
// object stored internally and return the result from the closest one.
class Scene : public Surface {
 private:
  std::vector<Surface*> sceneObjects;

 public:
  void addSurface(Surface* object) { sceneObjects.emplace_back(object); }

  virtual bool hit(Vector3f eyePos, Vector3f viewDirection, float tMin,
                   float tMax, HitRecord& rec) {
    bool wasHit = false;
    float smallestTSeen = tMax + 1;
    HitRecord smallestSeenRec;

    // iterate through all objects in scene
    for (Surface*& su : sceneObjects) {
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
