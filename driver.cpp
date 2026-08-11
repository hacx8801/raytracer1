/**
 * CPSC 4050 Final Project
 * Ray Tracing Group Hannah Cox and Stephen Martin
 * 00000000 University Fall 2023
 */

// include libraries
#include <omp.h>

#include <iostream>
#include <mutex>
#include <thread>

#include "libs/ppm_io.h"
// geometric objects for making up the scene
#include "geometry/Plane.hpp"
#include "geometry/Scene.hpp"
#include "geometry/Sphere.hpp"
#include "geometry/Surface.hpp"
#include "geometry/Triangle.hpp"
// lights to illuminate the objects
#include "light/AbsLight.hpp"
#include "light/PointLight.hpp"
#include "light/TubeLight.hpp"

std::mutex m;

using Eigen::Vector3f;

static int IMAGE_WIDTH = 400;
static int IMAGE_HEIGHT = 300;
// number of samples in each direction perpixel
static const int NUM_SAMPLES = 2;
// how far above a surface to cast a secondary ray to avoid
// numeric imprecision causing the ray to intersect
// the surface it was cast from
static const double BOUNCE_EPSILON = 0.0001;
static bool AA_ON = false;

Vector3f castRay(Vector3f eye, Vector3f dir, Surface &surface,
                 std::vector<AbsLight *> &sceneLights);
bool refract(Vector3f dir, Vector3f norm, float surfaceIor, Vector3f &newDir);
Vector3f reflect(Vector3f dir, Vector3f norm);
void workFunc(Vector3f eye, Vector3f dir, Surface &surface,
              std::vector<AbsLight *> &sceneLights,
              std::vector<Vector3f> &result);

int main() {
  std::cout << "Do you want Anti Aliasing On? Type 1 if yes or 0 for no"
            << std::endl;
  std::string buff;
  std::cin >> buff;
  if (atoi(buff.c_str()) == 1)
    AA_ON = true;

  std::cout << "Enter the desired height of the Image (Warning! Higher "
               "resolution will take longer!)"
            << std::endl;
  std::cin >> buff;
  IMAGE_HEIGHT = atoi(buff.c_str());
  while (IMAGE_HEIGHT == 0) {
    std::cout
        << "You've entered 0 (very funny), or an invalid height! Enter again!"
        << std::endl;
    std::cin >> buff;
    IMAGE_HEIGHT = atoi(buff.c_str());
  }
  std::cout << "Enter the desired width of the Image (Warning! Higher "
               "resolution will take longer!)"
            << std::endl;
  std::cin >> buff;
  IMAGE_WIDTH = atoi(buff.c_str());
  while (IMAGE_WIDTH == 0) {
    std::cout
        << "You've entered 0 (very funny), or an invalid width! Enter again!"
        << std::endl;
    std::cin >> buff;
    IMAGE_WIDTH = atoi(buff.c_str());
  }
  Eigen::initParallel();
  // we're working in right-handed coordinates so
  // the positive z-axis comes out of the screen
  // camera position in world space
  const float CAMERA_X = 30;
  const float CAMERA_Y = 5;
  const float CAMERA_Z = -50;
  Vector3f cameraPos(CAMERA_X, CAMERA_Y, CAMERA_Z);

  // up vector for camera position
  const float UP_X = 0;
  const float UP_Y = 1;
  const float UP_Z = 0;
  Vector3f upDirection(UP_X, UP_Y, UP_Z);

  // direction for the camera to look at
  const float LOOK_X = 0;
  const float LOOK_Y = 5;
  const float LOOK_Z = -50;
  Vector3f lookDirection(LOOK_X - CAMERA_X, LOOK_Y - CAMERA_Y,
                         LOOK_Z - CAMERA_Z);

  // construct basis for camera space U(X), V(Y), W(Z)
  Vector3f camW = -(lookDirection.normalized());
  Vector3f camU = (upDirection.cross(camW)).normalized();
  Vector3f camV = camW.cross(camU);
  // set up change of basis to world coordinates
  Matrix3f toWorld;
  toWorld.col(0) = camU;
  toWorld.col(1) = camV;
  toWorld.col(2) = camW;

  // compute the bounds for the pixel grid to cast viewing rays into
  // specified in CAMERA(!) space
  const float rightBound = IMAGE_WIDTH;
  const float leftBound = -rightBound;
  const float topBound = IMAGE_HEIGHT;
  const float bottomBound = -topBound;

  // fixed 90deg fov
  float d = topBound / tanf(M_PI_4);

  // array for camera space u v coordinates of pixel
  // positions on the image plane to cast to
  Vector3f *imagePlane = new Vector3f[IMAGE_HEIGHT * IMAGE_WIDTH];
  // corresponding array of color values per pixel
  Vector3f *pixelColors = new Vector3f[IMAGE_HEIGHT * IMAGE_WIDTH];

  // compute pixel positions
  int nthreads = omp_get_num_procs();
  omp_set_num_threads(nthreads);
#pragma omp parallel for collapse(2)
  for (int i = 0; i < IMAGE_HEIGHT; i++) {
    for (int j = 0; j < IMAGE_WIDTH; j++) {
      float pX = leftBound + (rightBound - leftBound) * (j + 0.5) / IMAGE_WIDTH;
      float pY =
          bottomBound + (topBound - bottomBound) * (i + 0.5) / IMAGE_HEIGHT;
      float pZ = -d;

      // change of basis to world space
      Vector3f point(pX, pY, pZ);
      imagePlane[i * IMAGE_WIDTH + j] = toWorld * point;
    }
  }

  // Create lights and add them to the list for the scene
  std::vector<AbsLight *> sceneLights;
  PointLight testLight(40.0, 20.0, -20.0, 0.6);
  // PointLight testLight2(0, 20.0, -60.0);
  // PointLight testLight3(-40.0, 20.0, -20.0);
  sceneLights.emplace_back(&testLight);
  // sceneLights.emplace_back(&testLight2);
  // sceneLights.emplace_back(&testLight3);
  TubeLight t1 = TubeLight(Vector3f(-50, 80, -30), Vector3f(50, 80, -30), 0.4);
  sceneLights.emplace_back(&t1);

  // Test sphere
  Sphere *testSphere = new Sphere(
      64, Vector3f(0.0, 0.5, 0.0), Vector3f(0, 1, 0), Vector3f(1.0, 1.0, 1.0),
      Vector3f(0.0, 0.0, 0.0), false, Vector3f(-30, 5, -65), 10);

  Sphere *testSphere2 =
      new Sphere(256, Vector3f(0, 0, 0.0), Vector3f(0.1, 0.1, 0.1),
                 Vector3f(1.0, 1.0, 1.0), Vector3f(1, 0.0, 0.0), true,
                 Vector3f(0, 10.0, -60.0), 10);

  Sphere *testSphere3 = new Sphere(
      512, Vector3f(0.0, 0.0, 0.0), Vector3f(0, 0, 0), Vector3f(1.0, 1.0, 1.0),
      Vector3f(1, 1, 1), false, Vector3f(-25, 5, -40), 10);

  Plane testPlane(1024, Vector3f(0, 0, 0), Vector3f(0, 0, 0),
                  Vector3f(0, 1.0, 1.0), Vector3f(1, 0, 0), false,
                  Vector3f(-100, -100, -30), Vector3f(100, -100, -30),
                  Vector3f(-100, 100, -30), Vector3f(100, 100, -30));
  Plane testPlane3(1024, Vector3f(0, 0, 0), Vector3f(0, 0, 0),
                   Vector3f(1.0, 1.0, 1.0), Vector3f(1, 0, 0), false,
                   Vector3f(-100, -100, -20), Vector3f(100, -100, -20),
                   Vector3f(-100, 100, -20), Vector3f(100, 100, -20));

  Plane *testPlane2 = new Plane(
      128, Vector3f(0.5, 0.5, 0.5), Vector3f(0, 1, 1), Vector3f(1.0, 1.0, 1.0),
      Vector3f(0, 0, 0), false, Vector3f(-100, -5, 100), Vector3f(100, -5, 100),
      Vector3f(-100, -5, -100), Vector3f(100, -5, -100));

  Scene view;
  // view.addSurface(&testPlane);
  view.addSurface(testPlane2);
  // view.addSurface(&testPlane3);
  view.addSurface(testSphere);
  view.addSurface(testSphere2);
  view.addSurface(testSphere3);
#pragma omp parallel for collapse(2)
  for (int i = 0; i < IMAGE_HEIGHT; i++) {
    for (int j = 0; j < IMAGE_WIDTH; j++) {
      Vector3f pixelDir = imagePlane[i * IMAGE_WIDTH + j];

      if (AA_ON) {
        Vector3f avgColor(0, 0, 0);
        std::vector<std::thread> rayThreads;
        std::vector<Vector3f> samples;
        for (int p = 0; p < NUM_SAMPLES; p++)
          for (int q = 0; q < NUM_SAMPLES; q++) {
            Vector3f subPixelOffset =
                pixelDir + toWorld * Vector3f((p + 0.5) / NUM_SAMPLES,
                                              (q + 0.5) / NUM_SAMPLES, 0);
            Vector3f dir = subPixelOffset - cameraPos;
            rayThreads.emplace_back(std::thread(
                workFunc, std::ref(cameraPos), std::ref(dir), std::ref(view),
                std::ref(sceneLights), std::ref(samples)));
          }
        for (unsigned int r = 0; r < rayThreads.size(); r++)
          rayThreads.at(r).join();

        for (const auto &c : samples)
          avgColor += c;

        pixelColors[i * IMAGE_WIDTH + j] =
            avgColor / (NUM_SAMPLES * NUM_SAMPLES);
      } else {
        pixelColors[i * IMAGE_WIDTH + j] =
            castRay(cameraPos, pixelDir - cameraPos, view, sceneLights);
      }
    }
  }

  uint8_t imageOut[3 * IMAGE_HEIGHT * IMAGE_WIDTH];
  unsigned long outPos = 0;
  for (int i = IMAGE_HEIGHT - 1; i >= 0; i--)
    for (int j = 0; j < IMAGE_WIDTH; j++) {
      imageOut[outPos] = pixelColors[i * IMAGE_WIDTH + j][0] * 255.99;
      imageOut[outPos + 1] = pixelColors[i * IMAGE_WIDTH + j][1] * 255.99;
      imageOut[outPos + 2] = pixelColors[i * IMAGE_WIDTH + j][2] * 255.99;
      outPos += 3;
    }

  // NOTE: The pixel grid has to be flipped vertically before output to a ppm
  PPM io;
  io.load(imageOut, IMAGE_HEIGHT, IMAGE_WIDTH, 255, "P3");
  io.write("./result.ppm");

  // free dynamic arrays
  delete[] pixelColors;
  delete[] imagePlane;

  return 0;
}

// TODO: make a generic light class to extend for area light computation
// make a for-each loop to support multiple lights
Vector3f castRay(Vector3f eye, Vector3f dir, Surface &surface,
                 std::vector<AbsLight *> &sceneLights) {
  // global intensity of ambient light
  const float G_INS_AMBIENT = 0.4;
  // shading information returned from the surface
  HitRecord rec;
  // color value to return

  if (surface.hit(eye, dir, 0, 500, rec)) {
    Vector3f pixelColor(0, 0, 0);

    // unit normal at ray intersection point
    Vector3f nHat = rec.surfaceNormal.normalized();
    // unit vector pointing toward camera from intersect point
    Vector3f vHat = (eye - rec.hitPoint).normalized();

    // test if the hit surface is a dielectric
    if (rec.isGlass) {

      Vector3f dHat = dir.normalized();
      Vector3f reflect = dHat - 2 * (dHat.dot(nHat) * nHat);
      // ray direction after refraction
      Vector3f newDir;
      // angle to use for schlick approximation
      float cos;

      // d dot n being negative means cos theta is positive
      // and we are entering the surface at an oblique angle
      if (dHat.dot(nHat) < 0) {
        refract(dHat, nHat, 1.5, newDir);
        cos = (-dHat).dot(nHat);
      } else {
        // check if we have total internal refraction
        // leaving the current medium
        if (refract(dHat, -nHat, 1 / 1.5, newDir)) {
          cos = newDir.dot(nHat);
        } else {
          return castRay(rec.hitPoint + BOUNCE_EPSILON * reflect, reflect,
                         surface, sceneLights);
        }
      }

      // find schlick approx
      float r0 = ((1.5 - 1) * (1.5 - 1)) / ((1.5 + 1) * (1.5 + 1));
      float r = r0 + (1 - r0) * pow(1 - cos, 5);

      return r * castRay(rec.hitPoint + BOUNCE_EPSILON * reflect, reflect,
                         surface, sceneLights) +
             (1 - r) * castRay(rec.hitPoint + BOUNCE_EPSILON * newDir, newDir,
                               surface, sceneLights);
    } else {
      // sum diffuse shading over light sources
      Vector3f diffuseColor(0, 0, 0);

      // sum specular highlights over light sources
      Vector3f specularColor(0, 0, 0);

      // compute the shading contribution from each light source;
      for (auto &light : sceneLights) {
        // normalized light vector
        Vector3f lightDir = light->getLightDir(vHat, nHat, rec.hitPoint);
        Vector3f lHat = lightDir.normalized();
        // bisecting unit vector between view and light for specular highlight
        Vector3f halfVector = (vHat + lHat).normalized();

        // light intensity we're using a constant for so it is always neutral
        // (this will go in the Light class)
        float Il = light->getIns();

        HitRecord shadowRec;
        if (surface.hit(rec.hitPoint + BOUNCE_EPSILON * lHat, lHat, 0, 20,
                        shadowRec)) {
          Vector3f pointToSurface = shadowRec.hitPoint - rec.hitPoint;
          Vector3f pointToLight = lightDir - rec.hitPoint;
          // light intensity falls off (the point is under darker shadow) as
          // point-object/point-light ratio increases
          Il *= std::min(1.0f, pointToSurface.norm() /
                                   std::sqrt(pointToLight.norm()));
        }

        // compute diffuse color
        float diffuseDist = std::max(0.0f, lHat.dot(nHat));
        diffuseColor += Vector3f(rec.diffuseColor[0] * Il * diffuseDist,
                                 rec.diffuseColor[1] * Il * diffuseDist,
                                 rec.diffuseColor[2] * Il * diffuseDist);

        // compute specular color
        float specularDist =
            pow(std::max(0.0f, nHat.dot(halfVector)), rec.phongExponent);
        specularColor += Vector3f(rec.specularColor[0] * Il * specularDist,
                                  rec.specularColor[1] * Il * specularDist,
                                  rec.specularColor[2] * Il * specularDist);
      }

      // add ambient color
      pixelColor += Vector3f(rec.ambientColor[0] * G_INS_AMBIENT,
                             rec.ambientColor[1] * G_INS_AMBIENT,
                             rec.ambientColor[2] * G_INS_AMBIENT);

      // sum color contributions
      pixelColor += diffuseColor;

      // if the surface is a mirror, add the specular highlight after
      // scaling all the other non-reflected light to approximate
      // the mirror surface reflecting the light
      // mirror objects should have high Phong values
      if (rec.mirrorColor.norm() > 0.1) {
        const float SURFACE_CONTRIB = 0.2;
        const float MIRROR_CONTRIB = 0.8;
        Vector3f reflected = reflect(dir.normalized(), nHat);
        Vector3f mirrorColor =
            castRay(rec.hitPoint + BOUNCE_EPSILON * reflected, reflected,
                    surface, sceneLights);
        // weigh the reflected colors by the mirror color
        // of the object reflecting them
        mirrorColor[0] = rec.mirrorColor[0] * mirrorColor[0];
        mirrorColor[1] = rec.mirrorColor[1] * mirrorColor[1];
        mirrorColor[2] = rec.mirrorColor[2] * mirrorColor[2];

        pixelColor =
            SURFACE_CONTRIB * pixelColor + MIRROR_CONTRIB * mirrorColor;
      }

      // add specular highlight after the fact
      pixelColor += specularColor;
    }

    // saturate the sum so we don't have overflow
    // when the value is converted to integers
    pixelColor(0) = std::min(1.0f, pixelColor(0));
    pixelColor(1) = std::min(1.0f, pixelColor(1));
    pixelColor(2) = std::min(1.0f, pixelColor(2));
    return pixelColor;
  }

  return Vector3f(0, 0.5, 1);
}

// reflect a unit vector point toward point about
// the unit normal
Vector3f reflect(Vector3f dir, Vector3f norm) {
  return dir - 2 * (dir.dot(norm) * norm);
}

bool refract(Vector3f dir, Vector3f norm, float surfaceIor, Vector3f &newDir) {
  // dir and norm need to be UNIT vector
  // test for total internal refraction
  float dDotN = dir.dot(norm);
  // we assume the incident material is air so we ignore its IOR
  float cosPhi = 1 - ((1 - dDotN * dDotN) / (surfaceIor * surfaceIor));
  // return false if the square root is imaginary
  // there is total internal reflection
  if (cosPhi < 0)
    return false;

  cosPhi = sqrt(cosPhi);

  newDir = ((dir - norm * dDotN) / surfaceIor) - norm * cosPhi;

  return true;
}

void workFunc(Vector3f eye, Vector3f dir, Surface &surface,
              std::vector<AbsLight *> &sceneLights,
              std::vector<Vector3f> &result) {
  Vector3f output = castRay(eye, dir, surface, sceneLights);

  m.lock();
  result.emplace_back(output);
  m.unlock();
}
