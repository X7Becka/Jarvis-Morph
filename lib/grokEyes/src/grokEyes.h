#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "grokEyesTween.h"
#include "grokEyesContour.h"

// Version 2 renders the GrokBot-inspired eye rig only. The legacy style
// constants remain aliases so existing sketches keep compiling.
#define GROK_EYES_STYLE_GROKBOT 0
#define GROK_EYES_STYLE_NEON_MECHA GROK_EYES_STYLE_GROKBOT
#define GROK_EYES_STYLE_SOFT_PLASMA GROK_EYES_STYLE_GROKBOT
#define GROK_EYES_STYLE_PLAIN_BASIC GROK_EYES_STYLE_GROKBOT
#define GROK_EYES_STYLE_CUTE_TEAL GROK_EYES_STYLE_GROKBOT
#define GROK_EYES_STYLE_CANDY_KAWAII GROK_EYES_STYLE_GROKBOT

#ifndef GROK_EYES_STYLE
#define GROK_EYES_STYLE GROK_EYES_STYLE_GROKBOT
#endif

class grokEyes {
public:
  enum EyeStyle : uint8_t {
    GROKBOT = GROK_EYES_STYLE_GROKBOT,
    NEON_MECHA = GROKBOT,
    SOFT_PLASMA = GROKBOT,
    PLAIN_BASIC = GROKBOT,
    CUTE_TEAL = GROKBOT,
    CANDY_KAWAII = GROKBOT
  };

  // Compatibility enum retained from the 1.x API.
  enum Expression : uint8_t {
    NEUTRAL, HAPPY, SAD, ANGRY, SURPRISED,
    SLEEPY, SUSPICIOUS, EXCITED, SCARED, CONFUSED,
    LOVE, WINK, LAUGHING, CRYING, BORED,
    DETERMINED, DIZZY, EMBARRASSED, CURIOUS, EVIL,
    EXPRESSION_COUNT
  };

  // Compatibility aliases for the canonical 25 Grok expressions.
  enum XiaozhiExpression : uint8_t {
    XIAOZHI_NEUTRAL, XIAOZHI_HAPPY, XIAOZHI_LAUGHING, XIAOZHI_FUNNY,
    XIAOZHI_SAD, XIAOZHI_ANGRY, XIAOZHI_CRYING, XIAOZHI_LOVING,
    XIAOZHI_EMBARRASSED, XIAOZHI_SURPRISED, XIAOZHI_SHOCKED,
    XIAOZHI_THINKING, XIAOZHI_WINKING, XIAOZHI_COOL, XIAOZHI_RELAXED,
    XIAOZHI_DELICIOUS, XIAOZHI_KISSY, XIAOZHI_CONFIDENT,
    XIAOZHI_SLEEPY, XIAOZHI_SILLY, XIAOZHI_CONFUSED,
    XIAOZHI_EXPRESSION_COUNT
  };

  // Canonical expressions, in the reference geometry's original order.
  enum GrokExpression : uint8_t {
    GROK_EXPRESSION_NEUTRAL, GROK_EXPRESSION_SUSPICIOUS, GROK_EXPRESSION_HAPPY,
    GROK_EXPRESSION_SURPRISED, GROK_EXPRESSION_SAD, GROK_EXPRESSION_WINKING,
    GROK_EXPRESSION_THINKING, GROK_EXPRESSION_ANGRY, GROK_EXPRESSION_CONFIDENT,
    GROK_EXPRESSION_SILLY, GROK_EXPRESSION_SLEEPY, GROK_EXPRESSION_LAUGHING,
    GROK_EXPRESSION_CURIOUS, GROK_EXPRESSION_CRYING, GROK_EXPRESSION_CONFUSED,
    GROK_EXPRESSION_COOL, GROK_EXPRESSION_FUNNY, GROK_EXPRESSION_EXCITED,
    GROK_EXPRESSION_EVIL, GROK_EXPRESSION_DELICIOUS, GROK_EXPRESSION_LOVING,
    GROK_EXPRESSION_SHOCKED, GROK_EXPRESSION_RELAXED, GROK_EXPRESSION_KISSY,
    GROK_EXPRESSION_EMBARRASSED,
    GROK_EXPRESSION_COUNT
  };

  // Face geometry from nasawz/GrokBot; the renderer draws eyes only.
  enum GrokShape : uint8_t {
    SHAPE_BLOB, SHAPE_PEBBLE, SHAPE_BEAN, SHAPE_EGG, SHAPE_SQUIRCLE,
    SHAPE_TABLET, SHAPE_CAPSULE, SHAPE_CYLINDER, SHAPE_HEX, SHAPE_GEM,
    SHAPE_CRYSTAL, SHAPE_WEDGE, SHAPE_SHIELD, SHAPE_DOME, SHAPE_ARCH,
    SHAPE_CLOUD, SHAPE_TEARDROP, SHAPE_LEAF, SHAPE_COUNT
  };

  struct ShapePreset {
    float faceX, faceY, faceScaleX, faceScaleY, eyeScale;
  };

  // Omitted duration uses the configured spring (or 350 ms smooth mode).
  // Explicit 0 snaps immediately; 1..65534 selects a timed smooth transition.
  static const uint16_t DEFAULT_TRANSITION_MS = 65535;
  static constexpr float DEFAULT_SPRING_FREQUENCY = 18.0f;
  static const uint16_t DEFAULT_SMOOTH_TRANSITION_MS = 350;

  // Behavior states select an expression pool and animation cadence. They do
  // not draw a body or face outline.
  enum GrokState : uint8_t {
    STATE_SLEEPING, STATE_WAKING, STATE_IDLE, STATE_LISTENING,
    STATE_THINKING, STATE_SEARCHING, STATE_WORKING, STATE_EXCITED,
    STATE_SURPRISED, STATE_SUSPICIOUS, STATE_ANGRY, STATE_DROWSY,
    STATE_HAPPY, STATE_CURIOUS, STATE_CONFUSED, STATE_BORED,
    STATE_PROUD, STATE_SHY, STATE_SAD, STATE_LAUGHING, STATE_SCARED,
    STATE_PLAYFUL, STATE_CELEBRATE, STATE_ORBIT, STATE_RADAR,
    STATE_PROGRESS, STATE_SPAWNING, STATE_HUMMING, STATE_LOADING,
    STATE_DICTATING, STATE_WRITING, STATE_SENDING, STATE_RECEIVING,
    STATE_UPLOADING, STATE_NOTIFYING, STATE_ALERTING, STATE_DRAGGING,
    STATE_BOUNCING, STATE_POWERING_DOWN,
    STATE_COUNT
  };

  enum FitMode : uint8_t {
    FIT_CONTAIN,
    FIT_COVER,
    FIT_STRETCH
  };

  struct Theme {
    uint16_t background;
    uint16_t eye;
    uint16_t accent;
  };

  enum Eye : uint8_t { LEFT = 0, RIGHT = 1, BOTH = 2 };

  struct BlinkConfig {
    uint16_t closeMs = 90;
    uint16_t holdMs = 40;
    uint16_t openMs = 190;
    float closedScale = 0.035f; // 0 = fully closed, 1 = no compression
  };

  explicit grokEyes(
      TFT_eSPI &display,
      EyeStyle style = (EyeStyle)GROK_EYES_STYLE);
  ~grokEyes();
  grokEyes(const grokEyes &) = delete;
  grokEyes &operator=(const grokEyes &) = delete;

  // Optional canvas size reserves display space for a sketch's own UI.
  // Zero uses the full display; the eye canvas starts at the top-left.
  // CH13613 rounds canvas dimensions down to even values for 2x2 alignment.
  bool begin(uint8_t fps = 50, uint16_t canvasWidth = 0, uint16_t canvasHeight = 0);
  void end();
  void update();
  void draw();
  void drawToSprite();

  void setExpression(Expression expression,
                     uint16_t durationMs = DEFAULT_TRANSITION_MS);
  void setExpression(GrokExpression expression,
                     uint16_t durationMs = DEFAULT_TRANSITION_MS) {
    setGrokExpression(expression, durationMs);
  }
  void setExpression(XiaozhiExpression expression,
                     uint16_t durationMs = DEFAULT_TRANSITION_MS) {
    setXiaozhiExpression(expression, durationMs);
  }
  bool setExpression(const char *name,
                     uint16_t durationMs = DEFAULT_TRANSITION_MS);
  void setXiaozhiExpression(XiaozhiExpression expression,
                            uint16_t durationMs = DEFAULT_TRANSITION_MS);
  void setGrokExpression(GrokExpression expression,
                         uint16_t durationMs = DEFAULT_TRANSITION_MS);
  static const char *expressionName(GrokExpression expression);
  static bool expressionFromName(const char *name, GrokExpression &expression);
  static const char *expressionName(XiaozhiExpression expression);
  static bool expressionFromName(const char *name,
                                 XiaozhiExpression &expression);
  static GrokExpression resolveXiaozhiExpression(XiaozhiExpression expression);
  static XiaozhiExpression xiaozhiAlias(GrokExpression expression);

  void setShape(GrokShape shape, uint16_t durationMs = 300);
  bool setShape(const char *name, uint16_t durationMs = 300);
  static const char *shapeName(GrokShape shape);
  static bool shapeFromName(const char *name, GrokShape &shape);
  static ShapePreset shapePreset(GrokShape shape);
  GrokShape shape() const { return shape_; }
  void setSpringEnabled(bool enabled) { springEnabled_ = enabled; }
  void setSpringFrequency(float frequency); // natural frequency, 0.5..40 rad/s
  bool springEnabled() const { return springEnabled_; }
  float springFrequency() const { return springFrequency_; }
  void setFlipX(bool enabled) { flipX_ = enabled; }
  void reset(); // cancel transient animations; retain shape/layout/configuration

  void setState(GrokState state, bool autoExpression = true,
                uint16_t durationMs = DEFAULT_TRANSITION_MS);
  bool setState(const char *name, bool autoExpression = true,
                uint16_t durationMs = DEFAULT_TRANSITION_MS);
  static const char *stateName(GrokState state);
  static bool stateFromName(const char *name, GrokState &state);

  void blink(); // uses configured close / hold / open timing
  void blink(uint16_t durationMs); // scales configured phases to total duration
  void blinkEye(Eye eye, uint16_t durationMs = 0);
  void setBlinkConfig(const BlinkConfig &config);
  BlinkConfig blinkConfig() const { return blinkConfig_; }
  void setGaze(float x, float y, uint16_t durationMs = 220); // -100..100
  void setGazeNormalized(float x, float y, uint16_t durationMs = 220);
  void centerGaze(uint16_t durationMs = 220) { setGaze(0, 0, durationMs); }
  void setTurn(float degrees, uint16_t durationMs = 300);
  void spin(int8_t turns = 1, uint16_t durationMs = 1200);
  // All positions use the 240x240 design canvas. Defaults preserve the sheet.
  void setPosition(float x, float y, uint16_t durationMs = 300);
  void setEyeSpacing(float percent, uint16_t durationMs = 300);
  void setEyeOffset(Eye eye, float x, float y, uint16_t durationMs = 300);
  void setEyeSize(Eye eye, float widthPercent, float heightPercent,
                  uint16_t durationMs = 300);
  void setEyeScale(uint8_t percent, uint16_t durationMs = 0);
  void resetLayout(uint16_t durationMs = 300);
  void setAntialiasing(bool enabled) { antialiasing_ = enabled; }
  void setEmphasis(bool enabled) { emphasis_ = enabled; }
  void setMotionEnabled(bool enabled);
  void setLively(bool enabled);
  void setAutoBlink(bool enabled, uint16_t intervalMs = 0,
                    uint16_t variationMs = 0);
  void useStateBlinkCadence();
  void setAutoExpression(bool enabled);
  void setIdle(bool enabled, uint16_t intervalMs = 1800);
  void setFrameRate(uint8_t fps);
  void setFitMode(FitMode mode) {
    fitMode_ = mode;
    forceFullRefresh_ = true;
  }
  void setTheme(const Theme &theme) {
    theme_ = theme;
    forceFullRefresh_ = true;
  }
  void setColors(uint16_t background, uint16_t eye,
                 uint16_t accent = 0);

  Expression expression() const { return targetExpression_; }
  XiaozhiExpression xiaozhiExpression() const {
    return targetXiaozhiExpression_;
  }
  GrokExpression grokExpression() const { return targetGrokExpression_; }
  GrokState state() const { return state_; }
  bool isAnimating() const;
  bool isTransitioning() const { return morphDuration_ != 0; }
  EyeStyle eyeStyle() const { return GROKBOT; }
  // Projected contours from the latest frame, including gaze, tilt and blink.
  float projected[2][grok_eyes::kContourPoints][2]={};
  void stepHidden(){stepAnimations(millis());}
  void paintContour(const float *x,const float *y,uint16_t color){
    fillPolygon(x,y,grok_eyes::kContourPoints,color,2);
  }
  TFT_eSprite &sprite() { return sprite_; }
  uint16_t canvasWidth() const { return screenW_; }
  uint16_t canvasHeight() const { return screenH_; }
  uint32_t renderedFrames() const { return renderedFrames_; }

  static Theme lightTheme();
  // Default theme: pure-black RGB565 background (0x0000).
  static Theme darkTheme();
  // Compatibility palette names from 1.x.
  static Theme neonPalette() { return darkTheme(); }
  static Theme plasmaPalette() { return darkTheme(); }
  static Theme plainPalette() { return lightTheme(); }
  static Theme cuteTealPalette() { return darkTheme(); }
  static Theme candyPalette() { return darkTheme(); }

private:
  static const uint8_t SOURCE_POINTS_PER_EYE = grok_eyes::kSourcePoints;
  static const uint8_t POINTS_PER_EYE = grok_eyes::kContourPoints;
  static const int16_t VIRTUAL_SIZE = 240;

  enum MotionKind : uint8_t {
    MOTION_STILL,
    MOTION_BREATHE,
    MOTION_BOUNCE,
    MOTION_TILT,
    MOTION_SCAN,
    MOTION_TURN,
    MOTION_PULSE,
    MOTION_ALERT,
    MOTION_ORBIT,
    MOTION_DRIFT,
    MOTION_DART
  };

  struct StatePreset {
    uint8_t expressions[6];
    uint8_t expressionCount;
    uint16_t expressionMinMs;
    uint16_t expressionMaxMs;
    uint16_t blinkMinMs;
    uint16_t blinkMaxMs;
    MotionKind motion;
  };

  struct LivelyPreset {
    uint16_t blinkMinMs;
    uint16_t blinkMaxMs;
    uint16_t blinkDurationMs;
    uint16_t lookMinMs;
    uint16_t lookMaxMs;
    uint16_t lookMoveMs;
    uint16_t lookHoldMinMs;
    uint16_t lookHoldMaxMs;
    int8_t lookX;
    int8_t lookY;
    uint8_t doubleBlinkChance;
    uint8_t largeLookChance;
  };

  enum LivelyPhase : uint8_t {
    LIVELY_WAITING,
    LIVELY_HOLDING_LOOK,
    LIVELY_RETURNING
  };

  TFT_eSPI &tft_;
  TFT_eSprite sprite_;
  Theme theme_;
  FitMode fitMode_;
  uint16_t screenW_, screenH_;
  uint8_t fps_;
  bool spriteReady_, emphasis_, motionEnabled_, forceFullRefresh_;
  bool antialiasing_;
  uint16_t *coverage_;
  grok_eyes::Tween<4> layout_; // center x/y, spacing %, overall size %
  grok_eyes::Tween<4> eyeLayout_[2]; // offset x/y, width/height %
  grok_eyes::Tween<5> shapeLayout_; // offset x/y, face scale x/y, eye scale
  GrokShape shape_;
  bool flipX_, stateDriven_, springEnabled_, morphSpring_;
  float springFrequency_, activeSpringFrequency_;
  uint32_t lastFrameMicros_, renderedFrames_;
  int16_t frameMinY_, frameMaxY_, previousMinY_, previousMaxY_;
  int16_t frameMinX_, frameMaxX_, previousMinX_, previousMaxX_;

  Expression targetExpression_;
  XiaozhiExpression targetXiaozhiExpression_;
  GrokExpression targetGrokExpression_;
  GrokState state_;
  float fromPoints_[2][POINTS_PER_EYE][2];
  float toPoints_[2][POINTS_PER_EYE][2];
  // Preserve the original layout/scale pivot; adding collinear points must
  // not shift it toward the more densely subdivided parts of the contour.
  float fromCenters_[2][2], toCenters_[2][2];
  float morph_;
  uint32_t morphStart_;
  uint16_t morphDuration_;
  uint32_t motionStart_;
  float sampledMotionX_, sampledMotionY_, sampledMotionScale_;
  float sampledMotionTurn_;
  float outgoingMotionX_, outgoingMotionY_, outgoingMotionScale_;
  float outgoingMotionTurn_;

  float gazeX_, gazeY_, gazeFromX_, gazeFromY_;
  float gazeTargetX_, gazeTargetY_;
  uint32_t gazeStart_, gazeDuration_;
  float turnDegrees_, turnFromDegrees_;
  float turnTargetDegrees_;
  uint32_t turnStart_, turnDuration_;
  bool spinning_;
  int8_t spinTurns_;
  uint32_t spinStart_, spinDuration_;

  bool blinking_, autoBlink_, stateBlinkCadence_, lively_;
  BlinkConfig blinkConfig_, activeBlinkConfig_;
  bool customBlinkConfig_;
  Eye blinkingEye_;
  uint32_t blinkStart_, blinkDuration_, nextBlink_;
  uint16_t autoBlinkInterval_, autoBlinkVariation_;
  uint8_t pendingBlinks_;
  LivelyPhase livelyPhase_;
  uint32_t nextLivelyAction_, livelyPhaseAt_;
  bool autoExpression_, idle_;
  uint32_t nextExpression_, nextIdle_, stateStart_;
  uint16_t idleInterval_;

  static const int16_t
      expressionPoints_[GROK_EXPRESSION_COUNT][2][SOURCE_POINTS_PER_EYE][2]
          PROGMEM;
  static const uint8_t xiaozhiExpressionMap_[XIAOZHI_EXPRESSION_COUNT];
  static const uint8_t legacyExpressionMap_[EXPRESSION_COUNT];
  static const StatePreset statePresets_[STATE_COUNT];
  static const ShapePreset shapePresets_[SHAPE_COUNT];

  static uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b);
  static float clampFloat(float value, float minimum, float maximum);
  static float smoothStep(float value);
  static float waveAt(uint32_t now, uint16_t period, float amplitude,
                      uint16_t phase = 0);
  static Expression mapFromXiaozhi(XiaozhiExpression expression);
  static XiaozhiExpression mapToXiaozhi(Expression expression);

  int16_t pointCoordinate(GrokExpression expression, uint8_t eye,
                          uint8_t point, uint8_t axis) const;
  void loadTargetContour(GrokExpression expression);
  float displayedCenter(uint8_t eye, uint8_t axis) const;
  float displayedCoordinate(uint8_t eye, uint8_t point,
                            uint8_t axis) const;
  void captureDisplayedPoints();
  void captureMotion(uint32_t now);
  void sampleMorph(uint32_t now);
  void finishMorph(uint32_t now);
  void selectGrokExpression(GrokExpression expression,
                            uint16_t durationMs, bool lockExpression);
  void stepAnimations(uint32_t now);
  void sampleGaze(uint32_t now);
  void sampleTurn(uint32_t now);
  float blinkScale(uint32_t now, uint8_t eye) const;
  void scheduleBlink(uint32_t now);
  LivelyPreset livelyPreset() const;
  void scheduleLively(uint32_t now);
  void stepLively(uint32_t now);
  void scheduleExpression(uint32_t now);
  void selectStateExpression(uint16_t durationMs);
  MotionKind activeMotion() const;
  void sampleMotion(uint32_t now, float &x, float &y, float &scale,
                    float &turnDegrees) const;
  void drawEye(uint8_t eye, uint32_t now, float layoutScaleX,
               float layoutScaleY, float offsetX, float offsetY,
               float blink, float motionX, float motionY,
               float motionScale, float turnDegrees, float pairCenterX);
  void fillPolygon(const float *x, const float *y, uint8_t count,
                   uint16_t color,uint8_t samples=4);
};
