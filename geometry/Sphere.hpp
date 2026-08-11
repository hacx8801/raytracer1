/**
 * CPSC 4050 Final Project
 * Ray Tracing Group Hannah Cox and Stephen Martin
 * 00000000 University Fall 2023
 */

#pragma once

// include libraries
#include "Surface.hpp"
#include <iostream>

using Eigen::Vector3f;

class Sphere : public Surface {
private:
  // sphere center in WORLD COORDINATES
  Vector3f center;
  // sphere radius
  float radius;

public:
  Sphere() : center{0, 0, 0}, radius{1} {
    this->phongExponent = 0;
    this->ambientColor = Vector3f{0, 0, 0};
    this->diffuseColor = Vector3f{0, 0, 0};
    this->specularColor = Vector3f{0, 0, 0};
    this->mirrorColor = Vector3f{0, 0, 0};
    this->isGlass = false;
  }

  Sphere(int phongExponent, Vector3f ambientColor, Vector3f diffuseColor,
         Vector3f specularColor, Vector3f mirrorColor, bool isGlass,
         Vector3f center, float radius) {
    this->phongExponent = phongExponent;
    this->ambientColor = ambientColor;
    this->diffuseColor = diffuseColor;
    this->specularColor = specularColor;
    this->mirrorColor = mirrorColor;
    this->isGlass = isGlass;
    this->center = center;
    this->radius = radius;
  }

  virtual bool hit(Vector3f eyePos, Vector3f viewDirection, float tMin,
                   float tMax, HitRecord &rec) {
    // compute the A, B, and C terms for checking the discriminant
    float eqA = viewDirection.dot(viewDirection);
    float eqB = 2 * viewDirection.dot(eyePos - center);
    float eqC = (eyePos - center).dot(eyePos - center) - (radius * radius);

    // compute discriminant and check value
    // B^2 - 4AC...
    float eqDiscrim = (eqB * eqB) - (4 * eqA * eqC);
    // std::cout << eqDiscrim << std::endl;

    // the square root is imaginary and has no real solution
    // when the discriminant is negative
    if (eqDiscrim < 0) {
      return false;
    }

    // past this point we know the sphere and the ray intersect,
    // but we only care if the intersection is in range

    // compute the intersection t value(s)
    float tVal = 0;

    if (eqDiscrim == 0) {
      tVal = -eqB / (2 * eqA);
    } else {
      float t1 = (-eqB + sqrt(eqDiscrim)) / (2 * eqA);
      float t2 = (-eqB - sqrt(eqDiscrim)) / (2 * eqA);

      // pick the closest intersection point
      // and choose to render or not based on that
      // NOTE that this will NOT render a sphere that is
      // partially behind the camera
      tVal = std::min(t1, t2);
    }

    // return false if the intersection is out of range
    if (tVal < tMin || tVal > tMax) {
      return false;
    }

    // ... NOW we have a good hit and can fill out the record

    // compute the unit normal at the intersection point
    Vector3f hitPoint = eyePos + (tVal * viewDirection);
    // unit normal is (p - c) / R
    Vector3f uNorm = (hitPoint - center) / radius;

    // fill out record
    rec.ambientColor = this->ambientColor;
    rec.diffuseColor = this->diffuseColor;
    rec.specularColor = this->specularColor;
    rec.mirrorColor = this->mirrorColor;
    rec.isGlass = this->isGlass;
    rec.phongExponent = this->phongExponent;
    rec.surfaceNormal = uNorm;
    rec.hitPoint = hitPoint;
    rec.tVal = tVal;
    return true;
  }
};
