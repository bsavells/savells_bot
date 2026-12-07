#include "face.h"

namespace {

// Screen is 480x320 in landscape. The board has no PSRAM, so instead of a
// full-screen buffer we redraw three small regions: one sprite is reused for
// both eyes and a second one holds the mouth.
constexpr int kEyeSpriteW = 170;
constexpr int kEyeSpriteH = 160;
constexpr int kLeftEyeX = 55;
constexpr int kRightEyeX = 255;
constexpr int kEyeY = 40;

constexpr int kMouthSpriteW = 200;
constexpr int kMouthSpriteH = 70;
constexpr int kMouthX = 140;
constexpr int kMouthY = 228;

constexpr uint32_t kFrameMs = 33;
constexpr uint32_t kBlinkMs = 260;
constexpr float kMinEyeH = 8.0f;

const char *const kNames[] = {"neutral",  "happy",    "sad",       "angry",
                              "surprised", "sleepy",  "curious",   "thinking",
                              "listening", "speaking"};

float ease(float from, float to, float k) { return from + (to - from) * k; }

}  // namespace

// eyeW eyeH radius | tilt lidTop cheek asym | mouthCurve mouthOpen mouthW |
// gazeX gazeY | red green blue
const Face::Shape Face::kShapes[] = {
    /* Neutral   */ {100, 110, 28, 0, 0, 0, 0, 0.25f, 0, 90, 0, 0, 0, 220, 255},
    /* Happy     */ {105, 100, 30, 0, 0, 0.55f, 0, 1, 0, 120, 0, 0, 0, 255, 200},
    /* Sad       */ {95, 95, 28, -0.6f, 0.1f, 0, 0, -0.9f, 0, 90, 0, 8, 60, 130, 255},
    /* Angry     */ {105, 90, 22, 0.8f, 0.05f, 0, 0, -0.6f, 0, 80, 0, 0, 255, 60, 40},
    /* Surprised */ {105, 135, 45, 0, 0, 0, 0, 0, 0.7f, 45, 0, -4, 120, 240, 255},
    /* Sleepy    */ {105, 90, 28, 0, 0.6f, 0, 0, 0, 0, 60, 0, 10, 90, 120, 200},
    /* Curious   */ {95, 105, 28, 0, 0, 0, 0.25f, 0.3f, 0, 70, 10, -4, 0, 220, 255},
    /* Thinking  */ {95, 100, 28, 0.15f, 0.15f, 0, 0.1f, -0.1f, 0, 50, 14, -14, 180, 120, 255},
    /* Listening */ {108, 120, 34, 0, 0, 0, 0, 0.3f, 0, 70, 0, 0, 80, 255, 120},
    /* Speaking  */ {100, 110, 28, 0, 0, 0, 0, 0.4f, 0, 100, 0, 0, 0, 220, 255},
};

const char *emotionName(Emotion e) {
  return e < Emotion::Count ? kNames[static_cast<int>(e)] : "?";
}

bool emotionFromName(const String &name, Emotion &out) {
  for (int i = 0; i < static_cast<int>(Emotion::Count); i++) {
    if (name.equalsIgnoreCase(kNames[i])) {
      out = static_cast<Emotion>(i);
      return true;
    }
  }
  return false;
}

Face::Face(TFT_eSPI &tft) : tft_(tft), eye_(&tft), mouth_(&tft) {
  cur_ = kShapes[0];
}

bool Face::begin() {
  eye_.setColorDepth(16);
  mouth_.setColorDepth(16);
  if (!eye_.createSprite(kEyeSpriteW, kEyeSpriteH)) return false;
  if (!mouth_.createSprite(kMouthSpriteW, kMouthSpriteH)) return false;
  uint32_t now = millis();
  nextBlinkMs_ = now + 2000;
  nextGazeMs_ = now + 1500;
  return true;
}

void Face::setEmotion(Emotion e) {
  if (e < Emotion::Count) emotion_ = e;
}

void Face::pickNewGaze() {
  // Mostly look straight ahead, sometimes glance somewhere else.
  if (random(100) < 40) {
    gazeTargetX_ = 0;
    gazeTargetY_ = 0;
  } else {
    gazeTargetX_ = random(-14, 15);
    gazeTargetY_ = random(-8, 9);
  }
}

void Face::update() {
  uint32_t now = millis();
  uint32_t elapsed = now - lastFrameMs_;
  if (elapsed < kFrameMs) return;
  lastFrameMs_ = now;
  float dt = min(elapsed, (uint32_t)100) / 1000.0f;

  // Ease every shape value toward the target expression.
  const Shape &t = kShapes[static_cast<int>(emotion_)];
  float k = 1.0f - expf(-dt * 9.0f);
  cur_.eyeW = ease(cur_.eyeW, t.eyeW, k);
  cur_.eyeH = ease(cur_.eyeH, t.eyeH, k);
  cur_.radius = ease(cur_.radius, t.radius, k);
  cur_.tilt = ease(cur_.tilt, t.tilt, k);
  cur_.lidTop = ease(cur_.lidTop, t.lidTop, k);
  cur_.cheek = ease(cur_.cheek, t.cheek, k);
  cur_.asym = ease(cur_.asym, t.asym, k);
  cur_.mouthCurve = ease(cur_.mouthCurve, t.mouthCurve, k);
  cur_.mouthOpen = ease(cur_.mouthOpen, t.mouthOpen, k);
  cur_.mouthW = ease(cur_.mouthW, t.mouthW, k);
  cur_.gazeX = ease(cur_.gazeX, t.gazeX, k);
  cur_.gazeY = ease(cur_.gazeY, t.gazeY, k);
  cur_.red = ease(cur_.red, t.red, k);
  cur_.green = ease(cur_.green, t.green, k);
  cur_.blue = ease(cur_.blue, t.blue, k);

  // Wandering gaze.
  if ((int32_t)(now - nextGazeMs_) >= 0) {
    pickNewGaze();
    nextGazeMs_ = now + random(900, 3500);
  }
  float gk = 1.0f - expf(-dt * 12.0f);
  gazeX_ = ease(gazeX_, gazeTargetX_, gk);
  gazeY_ = ease(gazeY_, gazeTargetY_, gk);

  // Blinking: 0 = open, 1 = fully closed.
  float blink = 0;
  if (!blinking_ && (int32_t)(now - nextBlinkMs_) >= 0) {
    blinking_ = true;
    blinkStartMs_ = now;
  }
  if (blinking_) {
    float p = (now - blinkStartMs_) / (float)kBlinkMs;
    if (p >= 1.0f) {
      blinking_ = false;
      // Occasionally blink twice in a row.
      nextBlinkMs_ = now + (random(100) < 15 ? 150 : random(2000, 6000));
    } else {
      blink = sinf(p * PI);
    }
  }

  // Mouth flapping while speaking.
  if (emotion_ == Emotion::Speaking) {
    if ((int32_t)(now - nextTalkMs_) >= 0) {
      talkTarget_ = random(10, 100) / 100.0f;
      nextTalkMs_ = now + random(70, 150);
    }
  } else {
    talkTarget_ = 0;
  }
  talkOpen_ = ease(talkOpen_, talkTarget_, 1.0f - expf(-dt * 25.0f));

  drawEye(false, blink);
  eye_.pushSprite(kLeftEyeX, kEyeY);
  drawEye(true, blink);
  eye_.pushSprite(kRightEyeX, kEyeY);
  drawMouth(max(cur_.mouthOpen, talkOpen_));
  mouth_.pushSprite(kMouthX, kMouthY);
}

void Face::drawEye(bool rightEye, float blink) {
  uint16_t color = tft_.color565((uint8_t)cur_.red, (uint8_t)cur_.green,
                                 (uint8_t)cur_.blue);
  float w = cur_.eyeW;
  float openH = cur_.eyeH * (rightEye ? 1.0f + cur_.asym : 1.0f);
  float h = max(kMinEyeH, openH * (1.0f - blink));
  float r = min(cur_.radius, min(w, h) / 2.0f);

  // Keep the whole eye inside the sprite whatever the gaze is.
  float maxX = (kEyeSpriteW - w) / 2.0f - 1;
  float maxY = (kEyeSpriteH - openH) / 2.0f - 1;
  float cx = kEyeSpriteW / 2.0f + constrain(cur_.gazeX + gazeX_, -maxX, maxX);
  float cy = kEyeSpriteH / 2.0f + constrain(cur_.gazeY + gazeY_, -maxY, maxY);
  int x0 = (int)(cx - w / 2), y0 = (int)(cy - h / 2);
  int x1 = x0 + (int)w, y1 = y0 + (int)h;

  eye_.fillSprite(TFT_BLACK);
  eye_.fillSmoothRoundRect(x0, y0, (int)w, (int)h, (int)r, color, TFT_BLACK);

  // The eyelids are black shapes painted over the eye.
  if (cur_.lidTop > 0.01f) {
    eye_.fillRect(0, 0, kEyeSpriteW, y0 + (int)(h * cur_.lidTop), TFT_BLACK);
  }
  if (fabsf(cur_.tilt) > 0.02f) {
    int drop = (int)(fabsf(cur_.tilt) * h * 0.45f);
    // Angry lowers the inner corner, sad lowers the outer corner.
    bool lowAtRight = (cur_.tilt > 0) != rightEye;
    int lowX = lowAtRight ? x1 + 2 : x0 - 2;
    eye_.fillTriangle(x0 - 2, y0 - 2, x1 + 2, y0 - 2, lowX, y0 + drop,
                      TFT_BLACK);
  }
  if (cur_.cheek > 0.01f) {
    int cheekR = (int)(w * 0.9f);
    eye_.fillCircle((int)cx, y1 + cheekR - (int)(cur_.cheek * h * 0.5f), cheekR,
                    TFT_BLACK);
  }
}

void Face::drawMouth(float open) {
  uint16_t color = tft_.color565((uint8_t)cur_.red, (uint8_t)cur_.green,
                                 (uint8_t)cur_.blue);
  int cx = kMouthSpriteW / 2, cy = kMouthSpriteH / 2;
  mouth_.fillSprite(TFT_BLACK);

  if (open > 0.06f) {
    int w = max(30, (int)(cur_.mouthW * 0.7f));
    int h = 10 + (int)(open * 40);
    mouth_.fillSmoothRoundRect(cx - w / 2, cy - h / 2, w, h, min(w, h) / 2,
                               color, TFT_BLACK);
    return;
  }

  // Closed mouth: a thick curved line. Positive curve is a smile.
  float half = cur_.mouthW / 2.0f;
  for (float x = -half; x <= half; x += 2) {
    float t = x / half;
    float y = cy + cur_.mouthCurve * (16.0f * (1 - t * t) - 8.0f);
    mouth_.fillCircle(cx + (int)x, (int)y, 4, color);
  }
}
