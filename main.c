#define _POSIX_C_SOURCE 200809L

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define FRAMETIME_NS 16666667L
#define NS_PER_SEC 1000000000.0f

#define PI 3.1415927f
#define RAD_PER_DEGREE (PI / 180.0f)

#define SCREEN_WIDTH 50
#define SCREEN_HEIGHT 50
#define BYTES_PER_PIXEL 32

#define ARRAY_COUNT(ARR) ((int)(sizeof(ARR) / sizeof(ARR[0])))

#define ABS(VAL) (VAL < 0 ? -(VAL) : VAL)

struct vector2 {
  float x;
  float y;
};

typedef struct vector2 vector2;

struct matrix2 {
  struct vector2 columns[2];
};

typedef struct matrix2 matrix2;

struct color {
  float red;
  float green;
  float blue;
};

typedef struct color color;

struct edge {
  int vertex1Index;
  int vertex2Index;
};

typedef struct edge edge;

typedef color grid[SCREEN_HEIGHT][SCREEN_WIDTH];

enum framerate_level { Fast = 0, Mid = 1, Slow = 3 };

static int roundToInt(float value) {
  int result = (int)(ABS(value) + .5f);

  if (value < 0)
    result *= -1;

  return result;
}

static void mapVertexToGrid(grid grid, vector2 vertex, color color) {
  int gridX = roundToInt(vertex.x);
  int gridy = roundToInt(vertex.y);

  if (gridX >= 0 && gridX < SCREEN_WIDTH && gridy >= 0 && gridy < SCREEN_HEIGHT)
    grid[gridy][gridX] = color;
}

static vector2 vectorTransform(vector2 vector, matrix2 transformation) {
  vector2 result;

  result.x = vector.x * transformation.columns[0].x +
             vector.y * transformation.columns[1].x;
  result.y = vector.x * transformation.columns[0].y +
             vector.y * transformation.columns[1].y;

  return result;
}

static vector2 toScreenCoordinates(vector2 vector) {
  vector2 result = {.x = vector.x + (SCREEN_WIDTH / 2.0f),
                    .y = SCREEN_HEIGHT - (vector.y + (SCREEN_HEIGHT / 2.0f))};

  return result;
}

static float distance(vector2 vertex1, vector2 vertex2) {
  return sqrtf(powf(vertex1.x - vertex2.x, 2) + powf(vertex1.y - vertex2.y, 2));
}

static void drawLine(grid grid, vector2 vertex1, vector2 vertex2,
                     color brushColor) {
  float totalDistance = distance(vertex1, vertex2);

  if (totalDistance > 0) {
    float step = 1 / totalDistance;
    for (float t = 0; t <= 1.0f; t += step) {

      vector2 currentVertex = {(1.0f - t) * vertex1.x + t * vertex2.x,
                               (1.0f - t) * vertex1.y + t * vertex2.y};

      mapVertexToGrid(grid, currentVertex, brushColor);
    }
  }
}

static void plot(grid grid, vector2 *vertices, edge *edges, int edgesCount,
                 color brushColor) {
  for (int i = 0; i < edgesCount; i++) {
    vector2 vertex1 = toScreenCoordinates(vertices[edges[i].vertex1Index]);
    vector2 vertex2 = toScreenCoordinates(vertices[edges[i].vertex2Index]);

    drawLine(grid, vertex1, vertex2, brushColor);
  }
}

static void render(grid grid) {
  fputs("\033[H", stdout);
  char colorStr[30];

  int lastR = -1, lastG = -1, lastB = -1;

  for (int y = 0; y < SCREEN_HEIGHT; y++) {
    for (int x = 0; x < SCREEN_WIDTH; x++) {
      const float maxColorValue = 255.0f;
      const char pixelSymbol[] = "███";

      color pixelColor = grid[y][x];

      int r = (int)(pixelColor.red * maxColorValue);
      int g = (int)(pixelColor.green * maxColorValue);
      int b = (int)(pixelColor.blue * maxColorValue);

      if (r != lastR || g != lastG || b != lastB) {
        sprintf(colorStr, "\033[38;2;%d;%d;%dm%s", r, g, b, pixelSymbol);
        fputs(colorStr, stdout);

        lastR = r;
        lastG = g;
        lastB = b;
      } else {
        fputs(pixelSymbol, stdout);
      }
    }

    fputc('\n', stdout);
  }

  fputs("\033[0m", stdout);

  fflush(stdout);
}

long long toNanoSec(struct timespec ts) {
  return (long long)ts.tv_sec * 1000000000LL + (long long)ts.tv_nsec;
}

static char outBuffer[BYTES_PER_PIXEL * SCREEN_HEIGHT * SCREEN_WIDTH];

int main() {
#ifdef _WIN32
  SetConsoleOutputCP(CP_UTF8);
#endif
  setvbuf(stdout, outBuffer, _IOFBF, sizeof(outBuffer));

  matrix2 transformation = {0};

  vector2 vertices[3] = {{0, 0}, {6, 0}, {0, 6}};
  vector2 transformedVerticies[3] = {0};

  edge edges[3] = {{0, 1}, {1, 2}, {2, 0}};

  color brushColor = (color){1.0f, 0, 0};

  struct timespec start = {0};
  struct timespec end = {0};

  long long elapsedTimeNs = 0;

  float theta = 0;
  const float rotationSpeed = 90.0f;

  while (true) {
    clock_gettime(CLOCK_MONOTONIC, &start);

    grid grid = {0};

    float sinValue = sinf(theta);
    float cosValue = cosf(theta);

    transformation = (matrix2){.columns = {{
                                               cosValue,
                                               sinValue,
                                           },
                                           {-sinValue, cosValue}}};

    theta = fmodf(
        theta + (rotationSpeed * FRAMETIME_NS / NS_PER_SEC * RAD_PER_DEGREE),
        2 * PI);

    for (int i = 0; i < ARRAY_COUNT(vertices); i++)
      transformedVerticies[i] = vectorTransform(vertices[i], transformation);

    plot(grid, transformedVerticies, edges, ARRAY_COUNT(edges), brushColor);

    render(grid);

    clock_gettime(CLOCK_MONOTONIC, &end);

    elapsedTimeNs = toNanoSec(end) - toNanoSec(start);

    if (elapsedTimeNs < FRAMETIME_NS) {
      struct timespec delay = {.tv_nsec = FRAMETIME_NS - elapsedTimeNs};
      nanosleep(&delay, NULL);
    }
  }
}