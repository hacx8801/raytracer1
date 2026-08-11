/**
 * CPSC 4050 Final Project
 * Ray Tracing Group Hannah Cox and Stephen Martin
 * 00000000 University Fall 2023
 */	

#pragma once

// include libraries

#include <iostream>

#include "Surface.hpp"

using Eigen::Matrix3f;
using Eigen::Vector3f;

class Triangle : public Surface {
private:
  Vector3f vertA;
  Vector3f vertB;
  Vector3f vertC;

public:
  Triangle() {
    this->phongExponent = 0;
    this->ambientColor = Vector3f{0, 0, 0};
    this->diffuseColor = Vector3f{0, 0, 0};
    this->specularColor = Vector3f{0, 0, 0};
    this->mirrorColor = Vector3f{0, 0, 0};
    this->isGlass = false;
    this->vertA = Vector3f{0, 1, 0};
    this->vertB = Vector3f{-1, -1, 0};
    this->vertC = Vector3f{1, -1, 0};
  }

  Triangle(int phongExponent, Vector3f ambientColor, Vector3f diffuseColor,
           Vector3f specularColor, Vector3f mirrorColor, bool isGlass,
           Vector3f vertA, Vector3f vertB, Vector3f vertC) {
    this->phongExponent = phongExponent;
    this->ambientColor = ambientColor;
    this->diffuseColor = diffuseColor;
    this->specularColor = specularColor;
    this->mirrorColor = mirrorColor;
    this->isGlass = isGlass;
    this->vertA = vertA;
    this->vertB = vertB;
    this->vertC = vertC;
  }

  virtual bool hit(Vector3f eyePos, Vector3f viewDirection, float tMin,
                   float tMax, HitRecord &rec) {
// matrix A
// column 1
#define A (bcCoefficients(0, 0))
#define B (bcCoefficients(1, 0))
#define C (bcCoefficients(2, 0))
// column 2
#define D (bcCoefficients(0, 1))
#define E (bcCoefficients(1, 1))
#define F (bcCoefficients(2, 1))
// column 3
#define G (bcCoefficients(0, 2))
#define H (bcCoefficients(1, 2))
#define I (bcCoefficients(2, 2))
// product vector
#define J (bcProduct(0))
#define K (bcProduct(1))
#define L (bcProduct(2))

    // see Marschner FoCG 4.4 for this to make (some) sense
    Matrix3f bcCoefficients;
    bcCoefficients << vertA[0] - vertB[0], vertA[0] - vertC[0],
        viewDirection[0], vertA[1] - vertB[1], vertA[1] - vertC[1],
        viewDirection[1], vertA[2] - vertB[2], vertA[2] - vertC[2],
        viewDirection[2];

    Vector3f bcProduct;
    bcProduct << vertA[0] - eyePos[0], vertA[1] - eyePos[1],
        vertA[2] - eyePos[2];

    // submatrix determinants for reuse
    float ei_hf = E * I - H * F;
    float gf_di = G * F - D * I;
    float dh_eg = D * H - E * G;
    float ak_jb = A * K - J * B;
    float jc_al = J * C - A * L;
    float bl_kc = B * L - K * C;

    float detA = A * ei_hf + B * gf_di + C * dh_eg;
    float tVal = -((F * ak_jb + E * jc_al + D * bl_kc) / detA);

    if (tVal < tMin || tVal > tMax) {
      return false;
    }

    float gamma = (I * ak_jb + H * jc_al + G * bl_kc) / detA;

    if (gamma < 0 || gamma > 1) {
      return false;
    }

    float beta = (J * ei_hf + K * gf_di + L * dh_eg) / detA;

    if (beta < 0 || beta > (1 - gamma)) {
      return false;
    }
    // compute the unit normal at the intersection point
    Vector3f hitPoint = eyePos + (tVal * viewDirection);

    // normal is cross of edge differences
    Vector3f uNorm = /*(1-beta-gamma) * Vector3f(1,0,0) + beta * Vector3f(0,1,0)
                        + gamma*Vector3f(0,0,1);*/
        (vertB - vertA).cross(vertC - vertA);
    uNorm.normalize();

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
