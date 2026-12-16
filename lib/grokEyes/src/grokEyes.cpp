#include "grokEyes.h"

#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

namespace {
constexpr float kPi = 3.14159265358979323846f;

bool timeReached(uint32_t now, uint32_t target) {
  return target && (int32_t)(now - target) >= 0;
}
}  // namespace

#include "grokEyesExpressionData.inc"
#include "grokEyesShapeData.inc"

// Protocol aliases only: canonical IDs own geometry and animation behavior.
const uint8_t grokEyes::xiaozhiExpressionMap_[XIAOZHI_EXPRESSION_COUNT] = {
  GROK_EXPRESSION_NEUTRAL,
  GROK_EXPRESSION_HAPPY,
  GROK_EXPRESSION_LAUGHING,
  GROK_EXPRESSION_FUNNY,
  GROK_EXPRESSION_SAD,
  GROK_EXPRESSION_ANGRY,
  GROK_EXPRESSION_CRYING,
  GROK_EXPRESSION_LOVING,
  GROK_EXPRESSION_EMBARRASSED,
  GROK_EXPRESSION_SURPRISED,
  GROK_EXPRESSION_SHOCKED,
  GROK_EXPRESSION_THINKING,
  GROK_EXPRESSION_WINKING,
  GROK_EXPRESSION_COOL,
  GROK_EXPRESSION_RELAXED,
  GROK_EXPRESSION_DELICIOUS,
  GROK_EXPRESSION_KISSY,
  GROK_EXPRESSION_CONFIDENT,
  GROK_EXPRESSION_SLEEPY,
  GROK_EXPRESSION_SILLY,
  GROK_EXPRESSION_CONFUSED
};

// Legacy 1.x names also resolve to canonical IDs.
const uint8_t grokEyes::legacyExpressionMap_[EXPRESSION_COUNT] = {
  GROK_EXPRESSION_NEUTRAL,
  GROK_EXPRESSION_HAPPY,
  GROK_EXPRESSION_SAD,
  GROK_EXPRESSION_ANGRY,
  GROK_EXPRESSION_SURPRISED,
  GROK_EXPRESSION_SLEEPY,
  GROK_EXPRESSION_SUSPICIOUS,
  GROK_EXPRESSION_EXCITED,
  GROK_EXPRESSION_SHOCKED,     // scared
  GROK_EXPRESSION_CONFUSED,
  GROK_EXPRESSION_LOVING,      // love
  GROK_EXPRESSION_WINKING,     // wink
  GROK_EXPRESSION_LAUGHING,
  GROK_EXPRESSION_CRYING,
  GROK_EXPRESSION_RELAXED,     // bored
  GROK_EXPRESSION_CONFIDENT,   // determined
  GROK_EXPRESSION_FUNNY,       // dizzy
  GROK_EXPRESSION_EMBARRASSED,
  GROK_EXPRESSION_THINKING,    // legacy curious
  GROK_EXPRESSION_EVIL
};

#define STATE_PRESET(a,b,c,d,e,f,count,emin,emax,bmin,bmax,motion) \
  {{a,b,c,d,e,f},count,emin,emax,bmin,bmax,motion}
// Pools and cadences: nasawz/GrokBot (c) 2026 nasawz, BSD-3-Clause; see LICENSE.
const grokEyes::StatePreset grokEyes::statePresets_[STATE_COUNT] = {
  STATE_PRESET(13,22, 4, 0, 0, 0,3,6000,10000,   0,    0,MOTION_PULSE),
  STATE_PRESET(13, 0, 0, 0, 0, 0,1, 800,  800,   0,    0,MOTION_ALERT),
  STATE_PRESET( 0, 8, 0, 0, 0, 0,2,9000,16000,6000,14000,MOTION_STILL),
  STATE_PRESET(10, 1,19, 0, 0, 0,3,2800, 5000,3000, 7000,MOTION_TILT),
  STATE_PRESET( 8,16,14,17, 5, 0,5,2000, 3600,3500, 7000,MOTION_TILT),
  STATE_PRESET(15, 9, 3,20,12,18,6,1000, 1800,1600, 4000,MOTION_SCAN),
  STATE_PRESET( 7,16,11,10, 0, 0,4,1800, 3200,2800, 5500,MOTION_SCAN),
  STATE_PRESET( 2,17,21, 3,11, 0,5,1100, 2000,2000, 4000,MOTION_BOUNCE),
  STATE_PRESET( 3,21, 0, 0, 0, 0,2,2500, 4000,1800, 3500,MOTION_ALERT),
  STATE_PRESET(14, 5,23, 0, 0, 0,3,2600, 4500,4500, 8000,MOTION_TILT),
  STATE_PRESET( 7,16, 0, 0, 0, 0,2,2200, 3800,3500, 7000,MOTION_ALERT),
  STATE_PRESET( 4,22,13, 0, 0, 0,3,4000, 8000,   0,    0,MOTION_PULSE),
  STATE_PRESET( 2,11,17,19, 0, 0,4,2500, 4500,2500, 5000,MOTION_BOUNCE),
  STATE_PRESET( 3,21, 0,15, 0, 0,4,1800, 3200,2500, 5500,MOTION_TILT),
  STATE_PRESET(14, 5, 8, 0, 0, 0,3,2200, 3800,2800, 5500,MOTION_TILT),
  STATE_PRESET( 4,22, 0, 0, 0, 0,3,3500, 6000,4000, 8000,MOTION_PULSE),
  STATE_PRESET(15, 8, 2, 0, 0, 0,3,3500, 6000,3500, 7000,MOTION_TILT),
  STATE_PRESET( 0,24,13, 0, 0, 0,3,3000, 5500,3000, 6000,MOTION_TILT),
  STATE_PRESET( 4,13,22, 0, 0, 0,3,4000, 7000,4000, 8000,MOTION_PULSE),
  STATE_PRESET( 2,11,17, 0, 0, 0,3,1200, 2400,2500, 5000,MOTION_BOUNCE),
  STATE_PRESET( 3,21, 0, 0, 0, 0,2, 900, 1800,1200, 3000,MOTION_ALERT),
  STATE_PRESET( 2,17,11, 8, 0, 0,4,1500, 3000,2000, 4500,MOTION_BOUNCE),
  STATE_PRESET( 2, 8,17, 0, 0, 0,3,1400, 2600,2200, 4500,MOTION_BOUNCE),
  STATE_PRESET( 0, 8, 0, 0, 0, 0,2,4000, 8000,   0,    0,MOTION_TURN),
  STATE_PRESET( 0, 8, 0, 0, 0, 0,2,4000, 8000,   0,    0,MOTION_SCAN),
  STATE_PRESET( 0, 8, 0, 0, 0, 0,2,4000, 8000,   0,    0,MOTION_PULSE),
  STATE_PRESET( 3, 0, 0, 0, 0, 0,2,1200, 1200,   0,    0,MOTION_TURN),
  STATE_PRESET( 0, 8, 0, 0, 0, 0,2,5000, 9000,4000, 8000,MOTION_PULSE),
  STATE_PRESET( 0, 8, 0, 0, 0, 0,2,6000,10000,   0,    0,MOTION_PULSE),
  STATE_PRESET(10, 1,19, 0, 0, 0,3,4000, 8000,   0,    0,MOTION_SCAN),
  STATE_PRESET(15, 9, 0, 0, 0, 0,2,4000, 8000,   0,    0,MOTION_SCAN),
  STATE_PRESET( 0, 8, 0, 0, 0, 0,2,4000, 8000,   0,    0,MOTION_TURN),
  STATE_PRESET(19, 0, 8, 0, 0, 0,3,4000, 8000,   0,    0,MOTION_TURN),
  STATE_PRESET(15, 9, 8, 0, 0, 0,3,4000, 8000,   0,    0,MOTION_SCAN),
  STATE_PRESET( 3,21, 0, 0, 0, 0,3,1500, 2600,2000, 4000,MOTION_ALERT),
  STATE_PRESET( 3,21, 0, 0, 0, 0,2,2000, 3600,   0,    0,MOTION_ALERT),
  STATE_PRESET( 3,15, 0, 0, 0, 0,3,1600, 3000,2200, 4500,MOTION_TILT),
  STATE_PRESET( 2,17, 0, 0, 0, 0,2,3000, 6000,   0,    0,MOTION_BOUNCE),
  STATE_PRESET(13,22, 0, 0, 0, 0,2,6000, 9000,   0,    0,MOTION_PULSE)
};
#undef STATE_PRESET

grokEyes::grokEyes(TFT_eSPI &display, EyeStyle style)
    : tft_(display), sprite_(&display), theme_(darkTheme()),
      fitMode_(FIT_CONTAIN), screenW_(0), screenH_(0), fps_(50),
      spriteReady_(false), emphasis_(false),
      motionEnabled_(true), forceFullRefresh_(true),
      antialiasing_(true), coverage_(nullptr),
      shape_(SHAPE_BLOB), flipX_(false), stateDriven_(false),
      springEnabled_(true), morphSpring_(false),
      springFrequency_(DEFAULT_SPRING_FREQUENCY),
      activeSpringFrequency_(DEFAULT_SPRING_FREQUENCY),
      lastFrameMicros_(0), renderedFrames_(0),
      frameMinY_(0), frameMaxY_(-1), previousMinY_(0), previousMaxY_(-1),
      frameMinX_(0), frameMaxX_(-1), previousMinX_(0), previousMaxX_(-1),
      targetExpression_(NEUTRAL), targetXiaozhiExpression_(XIAOZHI_NEUTRAL),
      targetGrokExpression_(GROK_EXPRESSION_NEUTRAL), state_(STATE_IDLE),
      morph_(1.0f), morphStart_(0), morphDuration_(0),
      motionStart_(0), sampledMotionX_(0.0f), sampledMotionY_(0.0f),
      sampledMotionScale_(1.0f), sampledMotionTurn_(0.0f),
      outgoingMotionX_(0.0f), outgoingMotionY_(0.0f),
      outgoingMotionScale_(1.0f), outgoingMotionTurn_(0.0f),
      gazeX_(0), gazeY_(0), gazeFromX_(0), gazeFromY_(0),
      gazeTargetX_(0), gazeTargetY_(0), gazeStart_(0), gazeDuration_(0),
      turnDegrees_(0), turnFromDegrees_(0), turnTargetDegrees_(0),
      turnStart_(0), turnDuration_(0), spinning_(false), spinTurns_(1),
      spinStart_(0), spinDuration_(1200), blinking_(false), autoBlink_(true),
      stateBlinkCadence_(true), lively_(true),
      customBlinkConfig_(false), blinkingEye_(BOTH),
      blinkStart_(0), blinkDuration_(320),
      nextBlink_(0), autoBlinkInterval_(3200), autoBlinkVariation_(1700),
      pendingBlinks_(0), livelyPhase_(LIVELY_WAITING),
      nextLivelyAction_(0), livelyPhaseAt_(0),
      autoExpression_(false), idle_(false), nextExpression_(0), nextIdle_(0),
      stateStart_(0), idleInterval_(1800) {
  (void)style;
  resetLayout(0);
  setShape(SHAPE_BLOB, 0);
  loadTargetContour(GROK_EXPRESSION_NEUTRAL);
  memcpy(fromPoints_, toPoints_, sizeof(fromPoints_));
  memcpy(fromCenters_, toCenters_, sizeof(fromCenters_));
}

grokEyes::~grokEyes() { end(); }

uint16_t grokEyes::rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3));
}

grokEyes::Theme grokEyes::darkTheme() {
  Theme theme = {
    rgb565(0, 0, 0),
    rgb565(255, 253, 247),
    rgb565(91, 127, 229)
  };
  return theme;
}

grokEyes::Theme grokEyes::lightTheme() {
  Theme theme = {
    rgb565(241, 239, 232),
    rgb565(24, 26, 21),
    rgb565(91, 127, 229)
  };
  return theme;
}

void grokEyes::setColors(uint16_t background, uint16_t eye,
                             uint16_t accent) {
  theme_.background = background;
  theme_.eye = eye;
  theme_.accent = accent ? accent : eye;
  forceFullRefresh_ = true;
}

float grokEyes::clampFloat(float value, float minimum, float maximum) {
  return value < minimum ? minimum : value > maximum ? maximum : value;
}

float grokEyes::smoothStep(float value) {
  return grok_eyes::ease(value);
}

float grokEyes::waveAt(uint32_t now, uint16_t period,
                           float amplitude, uint16_t phase) {
  if (!period || amplitude == 0.0f) return 0.0f;
  const float angle = 2.0f * kPi * ((now + phase) % period) / period;
  return sinf(angle) * amplitude;
}

bool grokEyes::begin(uint8_t fps, uint16_t canvasWidth, uint16_t canvasHeight) {
  end();
  screenW_ = (uint16_t)tft_.width();
  screenH_ = (uint16_t)tft_.height();
  if (canvasWidth) screenW_ = min(screenW_, canvasWidth);
  if (canvasHeight) screenH_ = min(screenH_, canvasHeight);
#if defined(CH13613_DRIVER)
  // CH13613 windows start on even coordinates and end on odd coordinates.
  // Keep even the initial full refresh inside a caller's reserved canvas.
  screenW_ &= ~1U;
  screenH_ &= ~1U;
#endif
  if (!screenW_ || !screenH_) return false;
  setFrameRate(fps);
  sprite_.setColorDepth(16);
  spriteReady_ = sprite_.createSprite(screenW_, screenH_) != nullptr;
  if (!spriteReady_) return false;
  coverage_ = new (std::nothrow) uint16_t[screenW_];
  if (!coverage_) {
    end();
    return false;
  }

  const uint32_t now = millis();
  targetExpression_ = NEUTRAL;
  targetXiaozhiExpression_ = XIAOZHI_NEUTRAL;
  targetGrokExpression_ = GROK_EXPRESSION_NEUTRAL;
  state_ = STATE_IDLE;
  stateDriven_ = false;
  morphSpring_ = false;
  morph_ = 1.0f;
  morphStart_ = now;
  morphDuration_ = 0;
  motionStart_ = now;
  sampledMotionX_ = sampledMotionY_ = sampledMotionTurn_ = 0.0f;
  sampledMotionScale_ = 1.0f;
  outgoingMotionX_ = outgoingMotionY_ = outgoingMotionTurn_ = 0.0f;
  outgoingMotionScale_ = 1.0f;
  loadTargetContour(targetGrokExpression_);
  memcpy(fromPoints_, toPoints_, sizeof(fromPoints_));
  memcpy(fromCenters_, toCenters_, sizeof(fromCenters_));
  gazeX_ = gazeY_ = gazeFromX_ = gazeFromY_ = 0;
  gazeTargetX_ = gazeTargetY_ = 0;
  gazeDuration_ = turnDuration_ = 0;
  turnDegrees_ = turnFromDegrees_ = turnTargetDegrees_ = 0;
  setShape(shape_, 0);
  blinking_ = spinning_ = false;
  pendingBlinks_ = 0;
  livelyPhase_ = LIVELY_WAITING;
  livelyPhaseAt_ = 0;
  stateStart_ = now;
  forceFullRefresh_ = true;
  frameMinY_ = previousMinY_ = 0;
  frameMaxY_ = previousMaxY_ = -1;
  frameMinX_ = previousMinX_ = screenW_;
  frameMaxX_ = previousMaxX_ = -1;
  renderedFrames_ = 0;
  scheduleBlink(now);
  scheduleLively(now);
  scheduleExpression(now);
  nextIdle_ = now + idleInterval_;
  draw();
  lastFrameMicros_ = micros();
  return true;
}

void grokEyes::end() {
  if (spriteReady_) sprite_.deleteSprite();
  delete[] coverage_;
  coverage_ = nullptr;
  spriteReady_ = false;
}

void grokEyes::setFrameRate(uint8_t fps) {
  fps_ = constrain(fps, (uint8_t)15, (uint8_t)60);
  if (spriteReady_) lastFrameMicros_ = micros();
}

int16_t grokEyes::pointCoordinate(GrokExpression expression, uint8_t eye,
                                      uint8_t point, uint8_t axis) const {
  if (expression >= GROK_EXPRESSION_COUNT) expression = GROK_EXPRESSION_NEUTRAL;
  return (int16_t)pgm_read_word(
      &expressionPoints_[expression][eye][point][axis]);
}

void grokEyes::loadTargetContour(GrokExpression expression) {
  for (uint8_t eye = 0; eye < 2; ++eye) {
    float raw[SOURCE_POINTS_PER_EYE][2];
    toCenters_[eye][0] = toCenters_[eye][1] = 0;
    for (uint8_t p = 0; p < SOURCE_POINTS_PER_EYE; ++p) {
      for (uint8_t axis = 0; axis < 2; ++axis) {
        raw[p][axis] = pointCoordinate(expression, eye, p, axis);
        toCenters_[eye][axis] += raw[p][axis];
      }
    }
    for (uint8_t axis = 0; axis < 2; ++axis) toCenters_[eye][axis] /= SOURCE_POINTS_PER_EYE;
    grok_eyes::alignContour(raw, toPoints_[eye]);
  }
  // Jarvis: keep 20% of the original head travel. Apply one translation
  // to both contours and their pivots so the spring preserves asymmetry.
  for (int axis=0;axis<2;axis++) {
    float center=(toCenters_[0][axis]+toCenters_[1][axis])*.5f;
    float shift=(120.f-center)*.80f;
    for (int eye=0;eye<2;eye++) {
      toCenters_[eye][axis]+=shift;
      for (int p=0;p<POINTS_PER_EYE;p++) toPoints_[eye][p][axis]+=shift;
    }
  }
}

float grokEyes::displayedCenter(uint8_t eye, uint8_t axis) const {
  return fromCenters_[eye][axis] + (toCenters_[eye][axis] - fromCenters_[eye][axis]) * morph_;
}

float grokEyes::displayedCoordinate(uint8_t eye, uint8_t point,
                                        uint8_t axis) const {
  const float amount = clampFloat(morph_, 0.0f, 1.0f);
  const float from = fromPoints_[eye][point][axis];
  const float to = toPoints_[eye][point][axis];
  return from + (to - from) * amount;
}

void grokEyes::captureDisplayedPoints() {
  for (uint8_t eye = 0; eye < 2; ++eye) {
    for (uint8_t axis = 0; axis < 2; ++axis)
      fromCenters_[eye][axis] = displayedCenter(eye, axis);
    for (uint8_t point = 0; point < POINTS_PER_EYE; ++point) {
      fromPoints_[eye][point][0] = displayedCoordinate(eye, point, 0);
      fromPoints_[eye][point][1] = displayedCoordinate(eye, point, 1);
    }
  }
}

void grokEyes::captureMotion(uint32_t now) {
  sampleMorph(now);
  sampleMotion(now, sampledMotionX_, sampledMotionY_, sampledMotionScale_,
               sampledMotionTurn_);
}

void grokEyes::sampleMorph(uint32_t now) {
  if (!morphDuration_) return;
  const uint32_t elapsed = now - morphStart_;
  if (morphSpring_) {
    // Exact solution of the reference's critically damped spring:
    // x'' + 2*w*x' + w*w*(x-1) = 0, x(0)=x'(0)=0.
    // Sampling elapsed time avoids frame-rate dependence and catch-up loops.
    const float seconds = elapsed * 0.001f;
    const float decay = expf(-activeSpringFrequency_ * seconds);
    const float error = (1.0f + activeSpringFrequency_ * seconds) * decay;
    const float velocity = activeSpringFrequency_ * activeSpringFrequency_ *
        seconds * decay;
    morph_ = 1.0f - error;
    if (error < 0.001f && velocity < 0.001f) finishMorph(now);
    return;
  }
  if (elapsed >= morphDuration_) {
    finishMorph(now);
    return;
  }
  morph_ = smoothStep((float)elapsed / morphDuration_);
}

void grokEyes::finishMorph(uint32_t now) {
  morph_ = 1.0f;
  morphDuration_ = 0;
  morphSpring_ = false;
  captureDisplayedPoints();
  motionStart_ = now;
  outgoingMotionX_ = outgoingMotionY_ = outgoingMotionTurn_ = 0.0f;
  outgoingMotionScale_ = 1.0f;
  scheduleLively(now);
}

void grokEyes::setSpringFrequency(float frequency) {
  if (!isfinite(frequency) || frequency <= 0) return;
  springFrequency_ = clampFloat(frequency, 0.5f, 40.0f);
}

void grokEyes::selectGrokExpression(GrokExpression expression,
                                        uint16_t durationMs,
                                        bool lockExpression) {
  if (expression >= GROK_EXPRESSION_COUNT) return;
  if (lockExpression) {
    autoExpression_ = false;
    nextExpression_ = 0;
  }
  const uint32_t now = millis();
  sampleMorph(now);
  if (expression == targetGrokExpression_ && durationMs) return;

  pendingBlinks_ = 0;
  nextLivelyAction_ = 0;
  livelyPhase_ = LIVELY_WAITING;
  livelyPhaseAt_ = 0;
  sampleGaze(now);
  if (lively_ && (gazeX_ || gazeY_ || gazeDuration_))
    centerGaze(min(durationMs, (uint16_t)240));

  outgoingMotionX_ = sampledMotionX_;
  outgoingMotionY_ = sampledMotionY_;
  outgoingMotionScale_ = sampledMotionScale_;
  outgoingMotionTurn_ = sampledMotionTurn_;
  captureDisplayedPoints();
  targetGrokExpression_ = expression;
  targetXiaozhiExpression_ = xiaozhiAlias(expression);
  targetExpression_ = targetXiaozhiExpression_ < XIAOZHI_EXPRESSION_COUNT
      ? mapFromXiaozhi(targetXiaozhiExpression_) : NEUTRAL;
  loadTargetContour(expression);
  if (!durationMs) {
    morphStart_ = now;
    finishMorph(now);
  } else {
    morph_ = 0.0f;
    morphStart_ = now;
    morphSpring_ = durationMs == DEFAULT_TRANSITION_MS && springEnabled_;
    activeSpringFrequency_ = springFrequency_;
    morphDuration_ = durationMs == DEFAULT_TRANSITION_MS && !morphSpring_
        ? DEFAULT_SMOOTH_TRANSITION_MS : durationMs;
  }
}

const char *grokEyes::expressionName(GrokExpression expression) {
  static const char *const names[GROK_EXPRESSION_COUNT] = {
    "neutral", "suspicious", "happy", "surprised", "sad",
    "winking", "thinking", "angry", "confident", "silly",
    "sleepy", "laughing", "curious", "crying", "confused",
    "cool", "funny", "excited", "evil", "delicious",
    "loving", "shocked", "relaxed", "kissy", "embarrassed"
  };
  return expression < GROK_EXPRESSION_COUNT ? names[expression] : nullptr;
}

bool grokEyes::expressionFromName(const char *name, GrokExpression &expression) {
  if (!name) return false;
  for (uint8_t i = 0; i < GROK_EXPRESSION_COUNT; ++i) {
    if (strcmp(name, expressionName((GrokExpression)i)) == 0) {
      expression = (GrokExpression)i;
      return true;
    }
  }
  XiaozhiExpression alias;
  if (!expressionFromName(name, alias)) return false;
  expression = resolveXiaozhiExpression(alias);
  return true;
}

grokEyes::GrokExpression grokEyes::resolveXiaozhiExpression(XiaozhiExpression expression) {
  return expression < XIAOZHI_EXPRESSION_COUNT
      ? (GrokExpression)xiaozhiExpressionMap_[expression] : GROK_EXPRESSION_COUNT;
}

grokEyes::XiaozhiExpression grokEyes::xiaozhiAlias(GrokExpression expression) {
  for (uint8_t i = 0; i < XIAOZHI_EXPRESSION_COUNT; ++i)
    if (xiaozhiExpressionMap_[i] == expression) return (XiaozhiExpression)i;
  return XIAOZHI_EXPRESSION_COUNT;
}

const char *grokEyes::expressionName(XiaozhiExpression expression) {
  static const char *const names[XIAOZHI_EXPRESSION_COUNT] = {
    "neutral", "happy", "laughing", "funny", "sad", "angry",
    "crying", "loving", "embarrassed", "surprised", "shocked",
    "thinking", "winking", "cool", "relaxed", "delicious", "kissy",
    "confident", "sleepy", "silly", "confused"
  };
  return expression < XIAOZHI_EXPRESSION_COUNT ? names[expression] : nullptr;
}

bool grokEyes::expressionFromName(const char *name,
                                      XiaozhiExpression &expression) {
  if (!name) return false;
  for (uint8_t i = 0; i < XIAOZHI_EXPRESSION_COUNT; ++i) {
    if (strcmp(name, expressionName((XiaozhiExpression)i)) == 0) {
      expression = (XiaozhiExpression)i;
      return true;
    }
  }
  return false;
}

bool grokEyes::setExpression(const char *name, uint16_t durationMs) {
  GrokExpression expression;
  if (!expressionFromName(name, expression)) return false;
  setGrokExpression(expression, durationMs);
  return true;
}

void grokEyes::setXiaozhiExpression(XiaozhiExpression expression,
                                        uint16_t durationMs) {
  if (expression >= XIAOZHI_EXPRESSION_COUNT) return;
  setGrokExpression(resolveXiaozhiExpression(expression), durationMs);
}

void grokEyes::setGrokExpression(GrokExpression expression,
                                     uint16_t durationMs) {
  if (expression >= GROK_EXPRESSION_COUNT) return;
  if (!stateDriven_ && expression == targetGrokExpression_ && durationMs) {
    autoExpression_ = false;
    nextExpression_ = 0;
    return;
  }
  captureMotion(millis());
  stateDriven_ = false;
  stateStart_ = millis();
  selectGrokExpression(expression, durationMs, true);
}

void grokEyes::setExpression(Expression expression,
                                 uint16_t durationMs) {
  if (expression >= EXPRESSION_COUNT) return;
  setGrokExpression((GrokExpression)legacyExpressionMap_[expression], durationMs);
  targetExpression_ = expression;
}

grokEyes::Expression grokEyes::mapFromXiaozhi(
    XiaozhiExpression expression) {
  switch (expression) {
    case XIAOZHI_HAPPY: return HAPPY;
    case XIAOZHI_LAUGHING: return LAUGHING;
    case XIAOZHI_FUNNY: return DIZZY;
    case XIAOZHI_SAD: return SAD;
    case XIAOZHI_ANGRY: return ANGRY;
    case XIAOZHI_CRYING: return CRYING;
    case XIAOZHI_LOVING: return LOVE;
    case XIAOZHI_EMBARRASSED: return EMBARRASSED;
    case XIAOZHI_SURPRISED: return SURPRISED;
    case XIAOZHI_SHOCKED: return SCARED;
    case XIAOZHI_THINKING: return CURIOUS;
    case XIAOZHI_WINKING: return WINK;
    case XIAOZHI_COOL: return DETERMINED;
    case XIAOZHI_RELAXED: return BORED;
    case XIAOZHI_DELICIOUS: return HAPPY;
    case XIAOZHI_KISSY: return LOVE;
    case XIAOZHI_CONFIDENT: return DETERMINED;
    case XIAOZHI_SLEEPY: return SLEEPY;
    case XIAOZHI_SILLY: return DIZZY;
    case XIAOZHI_CONFUSED: return CONFUSED;
    default: return NEUTRAL;
  }
}

grokEyes::XiaozhiExpression grokEyes::mapToXiaozhi(
    Expression expression) {
  switch (expression) {
    case HAPPY: return XIAOZHI_HAPPY;
    case SAD: return XIAOZHI_SAD;
    case ANGRY: return XIAOZHI_ANGRY;
    case SURPRISED: return XIAOZHI_SURPRISED;
    case SLEEPY: return XIAOZHI_SLEEPY;
    case SUSPICIOUS: return XIAOZHI_THINKING;
    case EXCITED: return XIAOZHI_LAUGHING;
    case SCARED: return XIAOZHI_SHOCKED;
    case CONFUSED: return XIAOZHI_CONFUSED;
    case LOVE: return XIAOZHI_LOVING;
    case WINK: return XIAOZHI_WINKING;
    case LAUGHING: return XIAOZHI_LAUGHING;
    case CRYING: return XIAOZHI_CRYING;
    case BORED: return XIAOZHI_RELAXED;
    case DETERMINED: return XIAOZHI_CONFIDENT;
    case DIZZY: return XIAOZHI_FUNNY;
    case EMBARRASSED: return XIAOZHI_EMBARRASSED;
    case CURIOUS: return XIAOZHI_THINKING;
    case EVIL: return XIAOZHI_ANGRY;
    default: return XIAOZHI_NEUTRAL;
  }
}

const char *grokEyes::shapeName(GrokShape shape) {
  static const char *const names[SHAPE_COUNT] = {
    "blob", "pebble", "bean", "egg", "squircle", "tablet", "capsule",
    "cylinder", "hex", "gem", "crystal", "wedge", "shield", "dome",
    "arch", "cloud", "teardrop", "leaf"
  };
  return shape < SHAPE_COUNT ? names[shape] : nullptr;
}

bool grokEyes::shapeFromName(const char *name, GrokShape &shape) {
  if (!name) return false;
  for (uint8_t i = 0; i < SHAPE_COUNT; ++i) {
    if (strcmp(name, shapeName((GrokShape)i)) == 0) {
      shape = (GrokShape)i;
      return true;
    }
  }
  return false;
}

grokEyes::ShapePreset grokEyes::shapePreset(GrokShape shape) {
  return shapePresets_[shape < SHAPE_COUNT ? shape : SHAPE_BLOB];
}

void grokEyes::setShape(GrokShape shape, uint16_t durationMs) {
  if (shape >= SHAPE_COUNT) return;
  const ShapePreset &preset = shapePresets_[shape];
  const float target[] = {preset.faceX, preset.faceY, preset.faceScaleX,
                          preset.faceScaleY, preset.eyeScale};
  shapeLayout_.set(target, millis(), durationMs);
  shape_ = shape;
}

bool grokEyes::setShape(const char *name, uint16_t durationMs) {
  GrokShape shape;
  if (!shapeFromName(name, shape)) return false;
  setShape(shape, durationMs);
  return true;
}

void grokEyes::reset() {
  const uint32_t now = millis();
  const float gazeX = gazeTargetX_, gazeY = gazeTargetY_;
  blinking_ = spinning_ = false;
  pendingBlinks_ = 0;
  gazeDuration_ = turnDuration_ = 0;
  gazeX_ = gazeTargetX_;
  gazeY_ = gazeTargetY_;
  turnDegrees_ = turnTargetDegrees_;
  const GrokExpression target = stateDriven_
      ? (GrokExpression)statePresets_[state_].expressions[0] : targetGrokExpression_;
  selectGrokExpression(target, 0, false);
  setGaze(gazeX, gazeY, 0);
  scheduleBlink(now);
  scheduleLively(now);
  scheduleExpression(now);
}

const char *grokEyes::stateName(GrokState state) {
  static const char *const names[STATE_COUNT] = {
    "sleeping", "waking", "idle", "listening", "thinking", "searching",
    "working", "excited", "surprised", "suspicious", "angry", "drowsy",
    "happy", "curious", "confused", "bored", "proud", "shy", "sad",
    "laughing", "scared", "playful", "celebrate", "orbit", "radar",
    "progress", "spawning", "humming", "loading", "dictating", "writing",
    "sending", "receiving", "uploading", "notifying", "alerting",
    "dragging", "bouncing", "powering-down"
  };
  return state < STATE_COUNT ? names[state] : nullptr;
}

bool grokEyes::stateFromName(const char *name, GrokState &state) {
  if (!name) return false;
  for (uint8_t i = 0; i < STATE_COUNT; ++i) {
    if (strcmp(name, stateName((GrokState)i)) == 0) {
      state = (GrokState)i;
      return true;
    }
  }
  return false;
}

void grokEyes::setState(GrokState state, bool autoExpression,
                            uint16_t durationMs) {
  if (state >= STATE_COUNT) return;
  if (stateDriven_ && state_ == state && autoExpression_ == autoExpression && durationMs)
    return;
  captureMotion(millis());
  state_ = state;
  stateDriven_ = true;
  pendingBlinks_ = 0;
  stateStart_ = millis();
  autoExpression_ = autoExpression;
  const StatePreset &preset = statePresets_[state_];
  selectGrokExpression((GrokExpression)preset.expressions[0], durationMs,
                       false);
  scheduleExpression(stateStart_);
  if (stateBlinkCadence_) scheduleBlink(stateStart_);
  scheduleLively(stateStart_);
}

bool grokEyes::setState(const char *name, bool autoExpression,
                            uint16_t durationMs) {
  GrokState state;
  if (!stateFromName(name, state)) return false;
  setState(state, autoExpression, durationMs);
  return true;
}

void grokEyes::setGazeNormalized(float x, float y, uint16_t durationMs) {
  if (!isfinite(x) || !isfinite(y)) return;
  setGaze(clampFloat(x, -1, 1) * 100.0f, clampFloat(y, -1, 1) * 100.0f, durationMs);
}

void grokEyes::setGaze(float x, float y, uint16_t durationMs) {
  if (!isfinite(x) || !isfinite(y)) return;
  const uint32_t now = millis();
  sampleGaze(now);
  x = clampFloat(x, -100, 100);
  y = clampFloat(y, -100, 100);
  if (durationMs && x == gazeTargetX_ && y == gazeTargetY_) return;
  gazeFromX_ = gazeX_;
  gazeFromY_ = gazeY_;
  gazeTargetX_ = x;
  gazeTargetY_ = y;
  gazeStart_ = now;
  gazeDuration_ = durationMs;
  if (!durationMs) {
    gazeX_ = gazeTargetX_;
    gazeY_ = gazeTargetY_;
  }
}

void grokEyes::sampleGaze(uint32_t now) {
  if (!gazeDuration_) return;
  const uint32_t elapsed = now - gazeStart_;
  if (elapsed >= gazeDuration_) {
    gazeX_ = gazeTargetX_;
    gazeY_ = gazeTargetY_;
    gazeDuration_ = 0;
    return;
  }
  const float amount = smoothStep((float)elapsed / gazeDuration_);
  gazeX_ = gazeFromX_ + (gazeTargetX_ - gazeFromX_) * amount;
  gazeY_ = gazeFromY_ + (gazeTargetY_ - gazeFromY_) * amount;
}

void grokEyes::setTurn(float degrees, uint16_t durationMs) {
  if (!isfinite(degrees)) return;
  const uint32_t now = millis();
  sampleTurn(now);
  degrees = clampFloat(degrees, -180, 180);
  if (durationMs && degrees == turnTargetDegrees_) return;
  turnFromDegrees_ = turnDegrees_;
  turnTargetDegrees_ = degrees;
  turnStart_ = now;
  turnDuration_ = durationMs;
  if (!durationMs) turnDegrees_ = turnTargetDegrees_;
}

void grokEyes::sampleTurn(uint32_t now) {
  if (!turnDuration_) return;
  const uint32_t elapsed = now - turnStart_;
  if (elapsed >= turnDuration_) {
    turnDegrees_ = turnTargetDegrees_;
    turnDuration_ = 0;
    return;
  }
  const float amount = smoothStep((float)elapsed / turnDuration_);
  turnDegrees_ =
      turnFromDegrees_ + (turnTargetDegrees_ - turnFromDegrees_) * amount;
}

void grokEyes::spin(int8_t turns, uint16_t durationMs) {
  if (!turns || !durationMs) return;
  spinTurns_ = constrain(turns, (int8_t)-8, (int8_t)8);
  spinDuration_ = constrain(durationMs, (uint16_t)120, (uint16_t)30000);
  spinStart_ = millis();
  spinning_ = true;
}

void grokEyes::setPosition(float x, float y, uint16_t durationMs) {
  if (!isfinite(x) || !isfinite(y)) return;
  const float target[] = {clampFloat(x, -240, 480), clampFloat(y, -240, 480),
                         layout_.target(2), layout_.target(3)};
  layout_.set(target, millis(), durationMs);
}

void grokEyes::setEyeSpacing(float percent, uint16_t durationMs) {
  if (!isfinite(percent)) return;
  const float target[] = {layout_.target(0), layout_.target(1),
                         clampFloat(percent, 0, 250), layout_.target(3)};
  layout_.set(target, millis(), durationMs);
}

void grokEyes::setEyeOffset(Eye eye, float x, float y,
                               uint16_t durationMs) {
  if (eye > BOTH || !isfinite(x) || !isfinite(y)) return;
  const uint32_t now = millis();
  for (uint8_t i = 0; i < 2; ++i) {
    if (eye != BOTH && eye != i) continue;
    const float target[] = {clampFloat(x, -240, 240), clampFloat(y, -240, 240),
                           eyeLayout_[i].target(2), eyeLayout_[i].target(3)};
    eyeLayout_[i].set(target, now, durationMs);
  }
}

void grokEyes::setEyeSize(Eye eye, float widthPercent, float heightPercent,
                             uint16_t durationMs) {
  if (eye > BOTH || !isfinite(widthPercent) || !isfinite(heightPercent)) return;
  const uint32_t now = millis();
  for (uint8_t i = 0; i < 2; ++i) {
    if (eye != BOTH && eye != i) continue;
    const float target[] = {eyeLayout_[i].target(0), eyeLayout_[i].target(1),
        clampFloat(widthPercent, 10, 250), clampFloat(heightPercent, 10, 250)};
    eyeLayout_[i].set(target, now, durationMs);
  }
}

void grokEyes::setEyeScale(uint8_t percent, uint16_t durationMs) {
  const float target[] = {layout_.target(0), layout_.target(1), layout_.target(2),
                         clampFloat(percent, 50, 160)};
  layout_.set(target, millis(), durationMs);
}

void grokEyes::resetLayout(uint16_t durationMs) {
  const uint32_t now = millis();
  const float layout[] = {120, 120, 100, 100};
  const float eye[] = {0, 0, 100, 100};
  layout_.set(layout, now, durationMs);
  for (uint8_t i = 0; i < 2; ++i) eyeLayout_[i].set(eye, now, durationMs);
}

void grokEyes::setMotionEnabled(bool enabled) {
  if (motionEnabled_ == enabled) return;
  motionEnabled_ = enabled;
  motionStart_ = millis();
  sampledMotionX_ = sampledMotionY_ = sampledMotionTurn_ = 0.0f;
  sampledMotionScale_ = 1.0f;
  outgoingMotionX_ = outgoingMotionY_ = outgoingMotionTurn_ = 0.0f;
  outgoingMotionScale_ = 1.0f;
}

void grokEyes::setLively(bool enabled) {
  if (lively_ == enabled) return;
  lively_ = enabled;
  const uint32_t now = millis();
  pendingBlinks_ = 0;
  livelyPhase_ = LIVELY_WAITING;
  nextLivelyAction_ = livelyPhaseAt_ = 0;
  if (!enabled && (gazeX_ || gazeY_ || gazeDuration_)) centerGaze(260);
  scheduleBlink(now);
  scheduleLively(now);
}

void grokEyes::setBlinkConfig(const BlinkConfig &config) {
  if (!isfinite(config.closedScale)) return;
  blinkConfig_ = config;
  blinkConfig_.closeMs = constrain(config.closeMs, (uint16_t)1, (uint16_t)60000);
  blinkConfig_.holdMs = min(config.holdMs, (uint16_t)60000);
  blinkConfig_.openMs = constrain(config.openMs, (uint16_t)1, (uint16_t)60000);
  blinkConfig_.closedScale = clampFloat(config.closedScale, 0, 1);
  customBlinkConfig_ = true;
}

void grokEyes::blink() { blinkEye(BOTH); }

void grokEyes::blink(uint16_t durationMs) { blinkEye(BOTH, durationMs); }

void grokEyes::blinkEye(Eye eye, uint16_t durationMs) {
  if (eye > BOTH) return;
  const uint32_t now = millis();
  // Repeated blink requests cannot snap a half-closed eye back open.
  if (blinking_ && now - blinkStart_ < blinkDuration_) return;
  pendingBlinks_ = 0;
  activeBlinkConfig_ = blinkConfig_;
  const uint32_t total = (uint32_t)blinkConfig_.closeMs +
                        blinkConfig_.holdMs + blinkConfig_.openMs;
  if (durationMs) {
    const uint32_t duration = max((uint16_t)3, durationMs);
    activeBlinkConfig_.closeMs = (uint16_t)max(uint32_t(1), duration * blinkConfig_.closeMs / total);
    activeBlinkConfig_.holdMs = (uint16_t)min(duration * blinkConfig_.holdMs / total,
                                             duration - activeBlinkConfig_.closeMs - 1);
    activeBlinkConfig_.openMs = (uint16_t)(duration - activeBlinkConfig_.closeMs -
                                          activeBlinkConfig_.holdMs);
  }
  blinkDuration_ = (uint32_t)activeBlinkConfig_.closeMs +
                  activeBlinkConfig_.holdMs + activeBlinkConfig_.openMs;
  blinkingEye_ = eye;
  blinkStart_ = now;
  blinking_ = true;
  nextBlink_ = 0;
}

float grokEyes::blinkScale(uint32_t now, uint8_t eye) const {
  if (!blinking_ || (blinkingEye_ != BOTH && blinkingEye_ != eye)) return 1.0f;
  const uint32_t elapsed = now - blinkStart_;
  const BlinkConfig &b = activeBlinkConfig_;
  if (elapsed < b.closeMs)
    return 1.0f - (1.0f - b.closedScale) *
        grok_eyes::ease((float)elapsed / b.closeMs);
  if (elapsed < (uint32_t)b.closeMs + b.holdMs) return b.closedScale;
  return b.closedScale + (1.0f - b.closedScale) * grok_eyes::ease(
      (float)(elapsed - b.closeMs - b.holdMs) / b.openMs);
}

void grokEyes::setAutoBlink(bool enabled, uint16_t intervalMs,
                                uint16_t variationMs) {
  autoBlink_ = enabled;
  pendingBlinks_ = 0;
  if (intervalMs) {
    stateBlinkCadence_ = false;
    autoBlinkInterval_ = max((uint16_t)250, intervalMs);
    autoBlinkVariation_ = min(variationMs,
                              (uint16_t)(autoBlinkInterval_ - 100));
  } else {
    stateBlinkCadence_ = true;
  }
  scheduleBlink(millis());
}

void grokEyes::useStateBlinkCadence() {
  stateBlinkCadence_ = true;
  pendingBlinks_ = 0;
  scheduleBlink(millis());
}

void grokEyes::scheduleBlink(uint32_t now) {
  nextBlink_ = 0;
  if (!autoBlink_) return;
  uint32_t minimum = 0;
  uint32_t maximum = 0;
  if (!stateBlinkCadence_) {
    minimum = (uint32_t)autoBlinkInterval_ - autoBlinkVariation_;
    maximum = (uint32_t)autoBlinkInterval_ + autoBlinkVariation_;
  } else {
    const StatePreset &preset = statePresets_[state_];
    minimum = preset.blinkMinMs;
    maximum = preset.blinkMaxMs;
  }
  if (!minimum || !maximum) return;
  nextBlink_ = now + (uint32_t)random(minimum, (long)maximum + 1);
}

grokEyes::LivelyPreset grokEyes::livelyPreset() const {
  switch (activeMotion()) {
    case MOTION_BREATHE:
      return {2200, 4000, 300, 1200, 2200, 320, 350, 750,
              32, 12, 12, 20};
    case MOTION_BOUNCE:
      return {1600, 3000, 240, 900, 1800, 260, 260, 600,
              42, 15, 35, 28};
    case MOTION_TILT:
      return {2600, 4400, 320, 700, 1500, 420, 500, 1100,
              55, 24, 10, 24};
    case MOTION_SCAN:
      return {2400, 4000, 260, 500, 1100, 300, 300, 650,
              65, 12, 12, 34};
    case MOTION_TURN:
      return {2600, 4500, 280, 900, 1700, 360, 350, 800,
              38, 12, 8, 18};
    case MOTION_PULSE:
      return {1500, 2800, 420, 1300, 2400, 480, 600, 1200,
              24, 16, 18, 14};
    case MOTION_ALERT:
      return {1800, 3200, 210, 600, 1250, 220, 180, 450,
              36, 18, 22, 40};
    case MOTION_ORBIT:
      return {2300, 4200, 280, 900, 1700, 320, 300, 700,
              44, 24, 15, 25};
    case MOTION_DRIFT:
      return {3200, 5200, 300, 1800, 3200, 520, 700, 1400,
              50, 12, 8, 20};
    case MOTION_DART:
      return {1600, 3000, 230, 500, 1050, 180, 120, 300,
              70, 25, 30, 55};
    default:
      return {2800, 4800, 300, 1600, 2800, 320, 350, 800,
              28, 10, 8, 20};
  }
}

void grokEyes::scheduleLively(uint32_t now) {
  nextLivelyAction_ = 0;
  livelyPhaseAt_ = 0;
  livelyPhase_ = LIVELY_WAITING;
  if (!lively_ || morphDuration_) return;
  const LivelyPreset preset = livelyPreset();
  nextLivelyAction_ = now + (uint32_t)random(
      preset.lookMinMs, (long)preset.lookMaxMs + 1);
}

void grokEyes::stepLively(uint32_t now) {
  if (!lively_ || morphDuration_) return;
  const LivelyPreset preset = livelyPreset();
  if (livelyPhase_ == LIVELY_WAITING) {
    if (!gazeDuration_ && timeReached(now, nextLivelyAction_)) {
      // Most eye movements stay near the listener; occasional larger
      // saccades make the character inspect its surroundings. Keeping both
      // ranges prevents every glance from feeling equally mechanical.
      const bool largeLook = random(100) < preset.largeLookChance;
      const int8_t minimumX = max(
          (int8_t)1, (int8_t)(preset.lookX * (largeLook ? 55 : 12) / 100));
      const int8_t maximumX = max(
          minimumX, (int8_t)(preset.lookX * (largeLook ? 100 : 38) / 100));
      const int8_t maximumY = max(
          (int8_t)1, (int8_t)(preset.lookY * (largeLook ? 100 : 45) / 100));
      int8_t targetX = (int8_t)random(minimumX, (long)maximumX + 1);
      if (random(2)) targetX = -targetX;
      int8_t targetY = (int8_t)random(
          -(int16_t)maximumY, (int16_t)maximumY + 1);

      // Direction is part of the emotion: thought looks slightly upward,
      // tired/sad eyes settle downward, while a cool glance stays level.
      if (targetXiaozhiExpression_ < XIAOZHI_EXPRESSION_COUNT) {
        switch (targetXiaozhiExpression_) {
          case XIAOZHI_THINKING:
          case XIAOZHI_SURPRISED:
          case XIAOZHI_SHOCKED:
            targetY = (int8_t)-abs(targetY);
            break;
          case XIAOZHI_SAD:
          case XIAOZHI_CRYING:
          case XIAOZHI_EMBARRASSED:
          case XIAOZHI_SLEEPY:
            targetY = (int8_t)abs(targetY);
            break;
          case XIAOZHI_COOL:
          case XIAOZHI_CONFIDENT:
            targetY /= 3;
            break;
          default:
            break;
        }
      }
      setGaze(targetX, targetY, preset.lookMoveMs);
      livelyPhase_ = LIVELY_HOLDING_LOOK;
      livelyPhaseAt_ = now + preset.lookMoveMs + (uint32_t)random(
          preset.lookHoldMinMs, (long)preset.lookHoldMaxMs + 1);
    }
  } else if (livelyPhase_ == LIVELY_HOLDING_LOOK &&
             timeReached(now, livelyPhaseAt_)) {
    // The return is deliberately slower than the outward saccade.
    const uint16_t returnMs = preset.lookMoveMs + preset.lookMoveMs / 2;
    centerGaze(returnMs);
    livelyPhase_ = LIVELY_RETURNING;
    livelyPhaseAt_ = now + returnMs;
  } else if (livelyPhase_ == LIVELY_RETURNING &&
             timeReached(now, livelyPhaseAt_)) {
    scheduleLively(now);
  }
}

void grokEyes::setAutoExpression(bool enabled) {
  autoExpression_ = enabled;
  if (enabled) stateDriven_ = true;
  scheduleExpression(millis());
}

void grokEyes::scheduleExpression(uint32_t now) {
  nextExpression_ = 0;
  if (!autoExpression_) return;
  const StatePreset &preset = statePresets_[state_];
  nextExpression_ = now + (uint32_t)random(
      preset.expressionMinMs, (long)preset.expressionMaxMs + 1);
}

void grokEyes::selectStateExpression(uint16_t durationMs) {
  captureMotion(millis());
  const StatePreset &preset = statePresets_[state_];
  if (!preset.expressionCount) return;
  uint8_t choice = preset.expressions[random(preset.expressionCount)];
  if (preset.expressionCount > 1 && choice == targetGrokExpression_) {
    const uint8_t start = (uint8_t)random(preset.expressionCount);
    for (uint8_t offset = 0; offset < preset.expressionCount; ++offset) {
      const uint8_t candidate =
          preset.expressions[(start + offset) % preset.expressionCount];
      if (candidate != targetGrokExpression_) {
        choice = candidate;
        break;
      }
    }
  }
  selectGrokExpression((GrokExpression)choice, durationMs, false);
}

void grokEyes::setIdle(bool enabled, uint16_t intervalMs) {
  idle_ = enabled;
  idleInterval_ = max((uint16_t)300, intervalMs);
  nextIdle_ = millis() + idleInterval_;
}

grokEyes::MotionKind grokEyes::activeMotion() const {
  if (stateDriven_) return statePresets_[state_].motion;
  static const MotionKind expressionMotions[GROK_EXPRESSION_COUNT] = {
    MOTION_BREATHE, MOTION_TILT, MOTION_BOUNCE, MOTION_ALERT, MOTION_PULSE,
    MOTION_BOUNCE, MOTION_TILT, MOTION_ALERT, MOTION_DRIFT, MOTION_DART,
    MOTION_PULSE, MOTION_BOUNCE, MOTION_SCAN, MOTION_PULSE, MOTION_ORBIT,
    MOTION_DRIFT, MOTION_ORBIT, MOTION_BOUNCE, MOTION_ALERT, MOTION_BOUNCE,
    MOTION_BOUNCE, MOTION_ALERT, MOTION_PULSE, MOTION_TILT, MOTION_TILT
  };
  return expressionMotions[targetGrokExpression_];
}

void grokEyes::sampleMotion(uint32_t now, float &x, float &y,
                                float &scale, float &turnDegrees) const {
  x = 0.0f;
  y = 0.0f;
  scale = 1.0f;
  turnDegrees = 0.0f;
  if (!motionEnabled_) return;

  if (morphDuration_) {
    const float decay = 1.0f - smoothStep(morph_);
    x = outgoingMotionX_ * decay;
    y = outgoingMotionY_ * decay;
    scale = 1.0f + (outgoingMotionScale_ - 1.0f) * decay;
    turnDegrees = outgoingMotionTurn_ * decay;
    return;
  }

  const uint32_t clock = now - motionStart_;
  const float envelope = smoothStep(clampFloat(clock / 450.0f, 0.0f, 1.0f));
  switch (activeMotion()) {
    case MOTION_BREATHE:
      y = waveAt(clock, 3600, 0.8f);
      scale = 1.0f + waveAt(clock, 3600, 0.012f);
      break;
    case MOTION_BOUNCE:
      // Raised cosine: the old abs(sine) had a velocity corner at every
      // landing, which was visible as a one-frame hitch on a TFT.
      y = -1.7f + waveAt(clock, 1450, 1.7f, 363);
      scale = 1.009f - waveAt(clock, 1450, 0.009f, 363);
      break;
    case MOTION_TILT:
      x = waveAt(clock, 2600, 2.2f);
      turnDegrees = waveAt(clock, 2600, 2.8f);
      break;
    case MOTION_SCAN:
      x = waveAt(clock, 2800, 5.5f);
      y = waveAt(clock, 3600, 1.2f, 700);
      break;
    case MOTION_TURN:
      turnDegrees = waveAt(clock, 3200, 20.0f);
      break;
    case MOTION_PULSE:
      y = waveAt(clock, 3200, 1.2f);
      scale = 1.0f + waveAt(clock, 3200, 0.018f);
      break;
    case MOTION_ALERT:
      x = waveAt(clock, 900, 2.6f);
      y = waveAt(clock, 1200, 1.2f, 300);
      scale = 1.0f + waveAt(clock, 900, 0.012f, 225);
      break;
    case MOTION_ORBIT:
      x = waveAt(clock, 4200, 4.0f);
      y = waveAt(clock, 2700, 2.2f, 675);
      turnDegrees = waveAt(clock, 5400, 2.2f);
      break;
    case MOTION_DRIFT:
      x = waveAt(clock, 5200, 2.8f);
      y = waveAt(clock, 6400, 0.9f, 1200);
      turnDegrees = waveAt(clock, 5200, 4.0f);
      break;
    case MOTION_DART:
      x = waveAt(clock, 1250, 4.5f);
      y = waveAt(clock, 1750, 2.1f, 390);
      turnDegrees = waveAt(clock, 2400, 2.5f);
      break;
    default:
      break;
  }
  x *= envelope;
  y *= envelope;
  scale = 1.0f + (scale - 1.0f) * envelope;
  turnDegrees *= envelope;
}

void grokEyes::stepAnimations(uint32_t now) {
  sampleMorph(now);
  layout_.sample(now);
  for (uint8_t eye = 0; eye < 2; ++eye) eyeLayout_[eye].sample(now);
  shapeLayout_.sample(now);

  sampleGaze(now);
  sampleTurn(now);

  if (blinking_ && now - blinkStart_ >= blinkDuration_) {
    blinking_ = false;
    if (pendingBlinks_)
      nextBlink_ = now + 120;
    else
      scheduleBlink(now);
  }
  if (autoBlink_ && !blinking_ && !morphDuration_ &&
      timeReached(now, nextBlink_)) {
    const uint8_t queuedBlinks = pendingBlinks_;
    const LivelyPreset preset = livelyPreset();
    blinkEye(BOTH, customBlinkConfig_ ? 0 : (lively_ ? preset.blinkDurationMs : 320));
    if (queuedBlinks) {
      pendingBlinks_ = queuedBlinks - 1;
    } else if (lively_ && stateBlinkCadence_ && random(100) < preset.doubleBlinkChance) {
      pendingBlinks_ = 1;
    }
  }

  stepLively(now);

  if (autoExpression_ && timeReached(now, nextExpression_)) {
    selectStateExpression(DEFAULT_TRANSITION_MS);
    scheduleExpression(now);
  }

  if (idle_ && !lively_ && !morphDuration_ && !gazeDuration_ &&
      timeReached(now, nextIdle_)) {
    setGaze((int8_t)random(-55, 56), (int8_t)random(-35, 36), 350);
    nextIdle_ = now + idleInterval_ + random(idleInterval_ / 2 + 1);
  }

  if (spinning_ && now - spinStart_ >= spinDuration_) spinning_ = false;
}

bool grokEyes::isAnimating() const {
  return morphDuration_ || blinking_ || spinning_ || gazeDuration_ ||
      turnDuration_ || layout_.active() || eyeLayout_[0].active() ||
      eyeLayout_[1].active() || shapeLayout_.active();
}

void grokEyes::update() {
  if (!spriteReady_) return;
  const uint32_t now = micros();
  const uint32_t frameMicros = 1000000UL / fps_;
  const uint32_t elapsed = now - lastFrameMicros_;
  if (elapsed < frameMicros) return;
  lastFrameMicros_ += (elapsed / frameMicros) * frameMicros;
  draw();
}

void grokEyes::draw() {
  if (!spriteReady_) return;
  drawToSprite();
  if (forceFullRefresh_) {
    sprite_.pushSprite(0, 0);
  } else {
    int16_t dirtyMinY = screenH_;
    int16_t dirtyMaxY = -1;
    int16_t dirtyMinX = screenW_;
    int16_t dirtyMaxX = -1;
    if (previousMaxY_ >= previousMinY_ && previousMaxX_ >= previousMinX_) {
      dirtyMinY = previousMinY_;
      dirtyMaxY = previousMaxY_;
      dirtyMinX = previousMinX_;
      dirtyMaxX = previousMaxX_;
    }
    if (frameMaxY_ >= frameMinY_ && frameMaxX_ >= frameMinX_) {
      if (dirtyMaxY < dirtyMinY || frameMinY_ < dirtyMinY)
        dirtyMinY = frameMinY_;
      if (frameMaxY_ > dirtyMaxY) dirtyMaxY = frameMaxY_;
      dirtyMinX = min(dirtyMinX, frameMinX_);
      dirtyMaxX = max(dirtyMaxX, frameMaxX_);
    }
    const bool dirty = dirtyMaxY >= dirtyMinY && dirtyMaxX >= dirtyMinX;
    dirtyMinY = max((int16_t)0, (int16_t)(dirtyMinY - 2));
    dirtyMaxY = min((int16_t)(screenH_ - 1),
                    (int16_t)(dirtyMaxY + 2));
    dirtyMinX = max((int16_t)0, (int16_t)(dirtyMinX - 1));
    dirtyMaxX = min((int16_t)(screenW_ - 1), (int16_t)(dirtyMaxX + 1));
    if (dirty) {
#if defined(CH13613_DRIVER)
      // A cropped pushSprite splits narrower-than-sprite rectangles into
      // height-1 pushImage calls. CH13613 requires BOTH axes aligned to two
      // pixels, so those hardware windows cannot refresh the displayed eyes.
      // A full-width band takes TFT_eSPI's contiguous block path: one window,
      // even y/height, and no extra buffer or per-row address commands.
      dirtyMinY &= ~1;
      dirtyMaxY |= 1;
      sprite_.pushSprite(0, dirtyMinY, 0, dirtyMinY,
                         screenW_, dirtyMaxY - dirtyMinY + 1);
#else
      // Cropped sprites are sent row by row by TFT_eSPI. Keep one SPI
      // transaction open across the entire rectangle to avoid row overhead.
      tft_.startWrite();
      sprite_.pushSprite(dirtyMinX, dirtyMinY, dirtyMinX, dirtyMinY,
                         dirtyMaxX - dirtyMinX + 1, dirtyMaxY - dirtyMinY + 1);
      tft_.endWrite();
#endif
    }
  }
  previousMinY_ = frameMinY_;
  previousMaxY_ = frameMaxY_;
  previousMinX_ = frameMinX_;
  previousMaxX_ = frameMaxX_;
  forceFullRefresh_ = false;
  ++renderedFrames_;
}

void grokEyes::drawToSprite() {
  if (!spriteReady_) return;
  const uint32_t now = millis();
  stepAnimations(now);
  sprite_.fillSprite(theme_.background);
  frameMinY_ = screenH_;
  frameMaxY_ = -1;
  frameMinX_ = screenW_;
  frameMaxX_ = -1;

  float scaleX = (float)screenW_ / VIRTUAL_SIZE;
  float scaleY = (float)screenH_ / VIRTUAL_SIZE;
  if (fitMode_ != FIT_STRETCH) {
    const float uniform = fitMode_ == FIT_COVER
        ? max(scaleX, scaleY) : min(scaleX, scaleY);
    scaleX = uniform;
    scaleY = uniform;
  }
  const float offsetX = (screenW_ - VIRTUAL_SIZE * scaleX) * 0.5f;
  const float offsetY = (screenH_ - VIRTUAL_SIZE * scaleY) * 0.5f;

  float motionX, motionY, motionScale, motionTurn;
  sampleMotion(now, motionX, motionY, motionScale, motionTurn);
  sampledMotionX_ = motionX;
  sampledMotionY_ = motionY;
  sampledMotionScale_ = motionScale;
  sampledMotionTurn_ = motionTurn;
  float turn = turnDegrees_ + motionTurn;
  if (spinning_) {
    const float progress = smoothStep(
        (float)(now - spinStart_) / spinDuration_);
    turn += progress * 360.0f * spinTurns_;
  }
  const float pairCenterX = (displayedCenter(0, 0) + displayedCenter(1, 0)) * 0.5f;
  drawEye(0, now, scaleX, scaleY, offsetX, offsetY, blinkScale(now, 0),
          motionX, motionY, motionScale, turn, pairCenterX);
  drawEye(1, now, scaleX, scaleY, offsetX, offsetY, blinkScale(now, 1),
          motionX, motionY, motionScale, turn, pairCenterX);
}

void grokEyes::drawEye(uint8_t eye, uint32_t now, float layoutScaleX,
                           float layoutScaleY, float offsetX, float offsetY,
                           float blink, float motionX, float motionY,
                           float motionScale, float turnDegrees,
                           float pairCenterX) {
  (void)now;
  if (blink <= 0.0f) return;
  float baseX[POINTS_PER_EYE];
  float baseY[POINTS_PER_EYE];
  const float centroidX = displayedCenter(eye, 0);
  const float centroidY = displayedCenter(eye, 1);
  for (uint8_t point = 0; point < POINTS_PER_EYE; ++point) {
    baseX[point] = displayedCoordinate(eye, point, 0);
    baseY[point] = displayedCoordinate(eye, point, 1);
  }

  // Shape correction precedes projection. The upstream 114.2705 pivot is
  // shifted to 120 on our canvas. Body-only transforms do not affect eyes.
  const float faceScaleX = shapeLayout_.value(2);
  const float faceScaleY = shapeLayout_.value(3);
  const float originX = 120.0f + shapeLayout_.value(0);
  const float originY = 120.0f + shapeLayout_.value(1);
  const float correctedX = originX + (centroidX - 120.0f) * faceScaleX;
  const float correctedY = originY + (centroidY - 120.0f) * faceScaleY;
  const float radius = 105.0f * min(faceScaleX, faceScaleY);
  const float baseLongitude = asinf(clampFloat(
      (correctedX - originX) / radius, -1.0f, 1.0f));
  const float longitude = baseLongitude + turnDegrees * kPi / 180.0f;
  const float depth = cosf(longitude);
  if (depth <= 0.02f) return;
  const float perspective = max(depth, 0.02f) /
                            max(cosf(baseLongitude), 0.02f);
  const float gazeX = gazeX_ * 13.2f / 100.0f + motionX;
  const float gazeY = gazeY_ * 8.4f / 100.0f + motionY;
  const float projectedX = originX + radius * sinf(longitude) + gazeX +
      layout_.value(0) - 120.0f + eyeLayout_[eye].value(0) +
      (centroidX - pairCenterX) * faceScaleX * (layout_.value(2) / 100.0f - 1.0f);
  const float projectedY = correctedY + gazeY + layout_.value(1) - 120.0f +
      eyeLayout_[eye].value(1);
  float eyeScale = layout_.value(3) / 100.0f * motionScale * shapeLayout_.value(4);
  if (emphasis_) eyeScale *= 1.18f;
  const float pointScaleX = perspective * eyeScale * faceScaleX * eyeLayout_[eye].value(2) / 100;
  const float pointScaleY = blink * eyeScale * faceScaleY * eyeLayout_[eye].value(3) / 100;

  float x[POINTS_PER_EYE];
  float y[POINTS_PER_EYE];
  for (uint8_t point = 0; point < POINTS_PER_EYE; ++point) {
    const float transformedX = projectedX +
        (baseX[point] - centroidX) * pointScaleX;
    const float transformedY = projectedY +
        (baseY[point] - centroidY) * pointScaleY;
    const float screenX = flipX_ ? 2.0f * layout_.value(0) - transformedX : transformedX;
    x[point] = offsetX + screenX * layoutScaleX;
    y[point] = offsetY + transformedY * layoutScaleY;
    projected[eye][point][0]=x[point];
    projected[eye][point][1]=y[point];
  }

  fillPolygon(x, y, POINTS_PER_EYE, theme_.eye);
}

void grokEyes::fillPolygon(const float *x, const float *y,
                               uint8_t count, uint16_t color,uint8_t samples) {
  if (count < 3) return;
  float minY = y[0], maxY = y[0];
  for (uint8_t p = 1; p < count; ++p) {
    minY = min(minY, y[p]);
    maxY = max(maxY, y[p]);
  }
  const int firstY = max(0, (int)floorf(minY));
  const int lastY = min((int)screenH_ - 1, (int)ceilf(maxY) - 1);
  if (lastY < firstY) return;
  frameMinY_ = min(frameMinY_, (int16_t)firstY);
  frameMaxY_ = max(frameMaxY_, (int16_t)lastY);

  // Even/odd scan conversion handles concave intermediate morphs correctly.
  // Four vertical samples and analytic horizontal coverage retain subpixels
  // without a second framebuffer or per-frame allocation.
  if(!antialiasing_)samples=1;
  const uint16_t full = samples * 256;
  for (int row = firstY; row <= lastY; ++row) {
    memset(coverage_, 0, screenW_ * sizeof(*coverage_));
    int firstX = screenW_, lastX = -1;
    for (uint8_t s = 0; s < samples; ++s) {
      const float scanY = row + (s + 0.5f) / samples;
      float crossings[POINTS_PER_EYE];
      uint8_t n = 0;
      for (uint8_t p = 0, previous = count - 1; p < count; previous = p++) {
        if ((y[p] <= scanY && y[previous] > scanY) ||
            (y[previous] <= scanY && y[p] > scanY)) {
          const float hit = x[p] + (scanY - y[p]) *
              (x[previous] - x[p]) / (y[previous] - y[p]);
          uint8_t at = n++;
          while (at && crossings[at - 1] > hit) {
            crossings[at] = crossings[at - 1];
            --at;
          }
          crossings[at] = hit;
        }
      }
      for (uint8_t i = 0; i + 1 < n; i += 2) {
        const float left = clampFloat(crossings[i], 0, screenW_);
        const float right = clampFloat(crossings[i + 1], 0, screenW_);
        if (right <= left) continue;
        const int start = (int)floorf(left);
        const int finish = min((int)screenW_ - 1, (int)ceilf(right) - 1);
        firstX = min(firstX, start);
        lastX = max(lastX, finish);
        for (int col = start; col <= finish; ++col) {
          const float covered = min(right, col + 1.0f) - max(left, (float)col);
          coverage_[col] += (uint16_t)(covered * 256 + 0.5f);
        }
      }
    }
    if (firstX <= lastX) {
      frameMinX_ = min(frameMinX_, (int16_t)firstX);
      frameMaxX_ = max(frameMaxX_, (int16_t)lastX);
    }
    for (int col = firstX; col <= lastX; ++col) {
      uint16_t a = min(coverage_[col], full);
      if (!antialiasing_) a = a >= 128 ? full : 0;
      if (!a) continue;
      if (a == full) {
        const int start = col;
        while (col + 1 <= lastX && coverage_[col + 1] >= full) ++col;
        sprite_.drawFastHLine(start, row, col - start + 1, color);
      } else {
        const uint16_t bg = sprite_.readPixel(col, row);
        const uint32_t inv = full - a;
        const uint16_t r = (uint16_t)(((color >> 11) * a + (bg >> 11) * inv + full / 2) / full);
        const uint16_t g = (uint16_t)((((color >> 5) & 63) * a + ((bg >> 5) & 63) * inv + full / 2) / full);
        const uint16_t b = (uint16_t)(((color & 31) * a + (bg & 31) * inv + full / 2) / full);
        sprite_.drawPixel(col, row, (r << 11) | (g << 5) | b);
      }
    }
  }
}
