// Animated robot face: two eyes and a mouth, drawn with off-screen sprites.
#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

enum class Emotion : uint8_t {
  Neutral,
  Happy,
  Sad,
  Angry,
  Surprised,
  Sleepy,
  Curious,
  Thinking,
  Listening,
  Speaking,
  Count
};

const char *emotionName(Emotion e);
// Returns false if the name is not a known emotion.
bool emotionFromName(const String &name, Emotion &out);

class Face {
 public:
  explicit Face(TFT_eSPI &tft);

  // Returns false if there was not enough memory for the sprites.
  bool begin();
  void setEmotion(Emotion e);
  Emotion emotion() const { return emotion_; }
  // Call as often as possible; draws at most one frame per call.
  void update();

 private:
  // Everything that defines an expression. The face eases from the current
  // values toward the target values every frame.
  struct Shape {
    float eyeW, eyeH, radius;
    float tilt;        // +1 angry (inner edge low) .. -1 sad (outer edge low)
    float lidTop;      // 0..1 flat upper eyelid (sleepy)
    float cheek;       // 0..1 lower lid pushed up (smiling eyes)
    float asym;        // right eye height scale minus 1 (raised eyebrow)
    float mouthCurve;  // +1 smile .. -1 frown
    float mouthOpen;   // 0..1
    float mouthW;
    float gazeX, gazeY;  // resting gaze offset in pixels
    float red, green, blue;
  };

  static const Shape kShapes[];

  void drawEye(bool rightEye, float blink);
  void drawMouth(float open);
  void pickNewGaze();

  TFT_eSPI &tft_;
  TFT_eSprite eye_;
  TFT_eSprite mouth_;

  Emotion emotion_ = Emotion::Neutral;
  Shape cur_;
  float gazeX_ = 0, gazeY_ = 0;          // current wander offset
  float gazeTargetX_ = 0, gazeTargetY_ = 0;
  uint32_t lastFrameMs_ = 0;
  uint32_t nextBlinkMs_ = 0;
  uint32_t blinkStartMs_ = 0;
  bool blinking_ = false;
  uint32_t nextGazeMs_ = 0;
  float talkOpen_ = 0, talkTarget_ = 0;
  uint32_t nextTalkMs_ = 0;
};
