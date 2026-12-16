#pragma once
#include <math.h>
typedef float vec2 __attribute__ ((vector_size(sizeof(float) * 2)));
typedef float vec3 __attribute__ ((vector_size(sizeof(float) * 4)));
typedef float vec4 __attribute__ ((vector_size(sizeof(float) * 4)));

#define VEC2(x,y) (vec2){x, y}
#define VEC3(x,y,z) (vec3){x, y, z}
#define VEC4(x,y,z,w) (vec4){x, y, z, w}

#define DOT2(a,b) ((a)[0] * (b)[0] + (a)[1] * (b)[1])
#define DOT3(a,b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])
#define DOT4(a,b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2] + (a)[3] * (b)[3])

#define MAG2(a) (sqrt(DOT2(a,a)))
#define MAG3(a) (sqrt(DOT3(a,a)))
#define MAG4(a) (sqrt(DOT4(a,a)))

#define X(a) (a[0])
#define XY(a) VEC2(a[0], a[1])
#define XYZ(a) VEC3(a[0], a[1], a[2])

#define Y(a) (a[1])
#define Z(a) (a[2])

