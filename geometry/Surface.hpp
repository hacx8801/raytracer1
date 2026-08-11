/**
 * CPSC 4050 Final Project
 * Ray Tracing Group Hannah Cox and Stephen Martin
 * 00000000 University Fall 2023
 */

#pragma once

// include libraries
#include "../libs/Eigen/Dense"

using Eigen::Vector3f;

struct HitRecord;

class Surface {
protected:
  int phongExponent = 0;
  // object-specific portion of ambient lighting since global illumination is
  // hard
  Vector3f ambientColor;
  // diffuse color for Lambertian shading
  Vector3f diffuseColor;
  // color of specular highlights
  Vector3f specularColor;
  // affects the tint of mirror reflection (like gold)
  // note that a mirror ray will not be generated
  // when the mirror color is completely black
  Vector3f mirrorColor;
  bool isGlass;

public:
  // implemented by all things a ray might strike ie a surface
  virtual bool hit(Vector3f eyePos, Vector3f viewDirection, float tMin,
                   float tMax, HitRecord &rec) = 0;
};

struct HitRecord {
  // controls the distribution of the specular highlight
  int phongExponent = 0;
  // object-specific portion of ambient lighting since global illumination is
  // hard
  Vector3f ambientColor;
  // diffuse color for Lambertian shading
  Vector3f diffuseColor;
  // color of specular highlights
  Vector3f specularColor;
  // affects the tint of mirror reflection (like gold)
  // note that a mirror ray will not be generated
  // when the mirror color is completely black
  Vector3f mirrorColor;
  // says if the surface is dielectric or not
  bool isGlass;
  Vector3f surfaceNormal;
  // camera-space coordinates where the hit was
  Vector3f hitPoint;
  float tVal = 0;
};
