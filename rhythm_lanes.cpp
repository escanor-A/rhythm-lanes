/*
 ==========================================================================
  RHYTHM LANES  -  Computer Graphics course project (OpenGL / GLUT, C++)
 ==========================================================================
  الفكرة: لعبة ريذم 2D. نوتات مربعة بتنزل في 4 حارات (lanes) والمفاتيح
  D F J K بتضرب النوتة لما توصل الخط الأبيض (hit line).

  الملف مقسّم لـ 10 سيكشن مترقمين. كل سيكشن قبله هيدر بالمصري بيشرح
  بيعمل إيه وبيستخدم أنهي دوال من glut* / gl* وليه.

   1. Includes & Constants        (الثوابت: الأبعاد، نوافذ التوقيت، النقط)
   2. Data Structures             (struct للنوتة والـ Pattern)
   3. Pattern Data                (الـ 3 patterns كـ arrays فيها التوقيت)
   4. Global Game State           (المتغيرات اللي بتمثل حالة اللعبة)
   5. Drawing Helpers             (rect / circle / text)
   6. Game Logic                  (start / judge / miss / combo / health)
   7. Update (Timer)              (حركة الوقت + glutTimerFunc)
   8. Rendering                   (رسم الشاشات كلها)
   9. Input                       (الكيبورد)
  10. Init & main                 (تهيئة GLUT وتشغيل الـ loop)

  Compile (Linux):  g++ rhythm_lanes.cpp -o rhythm -lglut -lGL -lGLU
  Controls: D F J K = lanes | P = pause | R = restart | 1/2/3 = pattern
            ENTER/SPACE = start | ESC = quit
 ==========================================================================
*/

/* ==========================================================================
   SECTION 1 : Includes & Constants
   --------------------------------------------------------------------------
   السيكشن ده فيه الـ headers والثوابت اللي اللعبة كلها بتعتمد عليها.
   - <GL/glut.h> بيجيب دوال glut* (الويندو والـ input والـ timer) ودوال gl*
     (الرسم). على Windows/Mac الـ include بيختلف شوية (شوف الـ #ifdef).
   - إحنا بنشتغل في إحداثيات "منطقية" ثابتة: عرض 600 وارتفاع 800، بنظبطها
     بـ glOrtho في reshape() فمهما كبّرت الويندو اللعبة بتبان بنفس النسب.
   - نافذة التوقيت (hit window): الفرق بين وقت النوتة ووقت الضغطة بالـ ms.
        |diff| <= PERFECT_WINDOW  -> PERFECT
        |diff| <= GOOD_WINDOW     -> GOOD
        غير كده                    -> MISS
     مثال: النوتة وقتها 5000ms وإنت ضغطت عند 5030ms -> diff = 30 -> PERFECT.
     (ملحوظة: الـ idea doc كاتب PERFECT (100) و GOOD (50). إحنا فسّرناها
     إن 100 و 50 هما "النقط الأساسية" و النوافذ ±50ms و ±100ms. لو الدكتور
     قصده العكس، غيّر القيمتين تحت بس.)
   ========================================================================== */
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <vector>
#include <algorithm>

#ifdef __APPLE__
  #include <GLUT/glut.h>
#else
  #include <GL/glut.h>
#endif

const int   WIN_W = 600;            // عرض عالم اللعبة (logical units)
const int   WIN_H = 800;            // ارتفاع عالم اللعبة
const int   NUM_LANES = 4;
const float LANE_W = 100.0f;        // عرض الحارة
const float LANE_X0 = 100.0f;       // x بداية أول حارة (4 حارات * 100 = 400، فاضل 100 من كل جنب)
const float HIT_Y = 150.0f;         // y بتاع الخط الأبيض (الأصل (0,0) تحت شمال)
const float NOTE_SIZE = 64.0f;      // النوتة مربع ضلعه 64

const int   PERFECT_WINDOW = 50;    // ms  (±)
const int   GOOD_WINDOW    = 100;   // ms  (±)
const int   PERFECT_POINTS = 100;   // نقط أساسية قبل الـ multiplier
const int   GOOD_POINTS    = 50;
const float HOLD_RATE      = 0.1f;  // نقطة لكل ms بيتمسك فيها الـ hold (قبل الـ multiplier)
const int   HOLD_RELEASE_TOLERANCE = 150; // لو سيبت الـ hold قبل النهاية بأقل من 150ms يتحسب كمل
const int   HOLD_COMPLETE_BONUS = 50;

const float HEALTH_START = 50.0f;   // الـ groove bar من 0 لـ 100
const float HEALTH_PERFECT = 3.0f;
const float HEALTH_GOOD    = 1.5f;
const float HEALTH_MISS    = -8.0f;
const float HEALTH_BOMB    = -15.0f;
const int   BOMB_PENALTY   = 50;    // نقط بتتخصم لما تدوس على bomb

const int   TICK_MS = 16;           // الـ timer step الثابت (~60 تحديث في الثانية)
const int   END_PADDING_MS = 1500;  // بعد آخر نوتة بنستنى شوية وبعدين نظهر النتيجة

/* ==========================================================================
   SECTION 2 : Data Structures
   --------------------------------------------------------------------------
   هنا بنعرّف شكل البيانات. مفيش دوال OpenGL هنا.
   - NoteType: نوع النوتة (TAP ضغطة واحدة، HOLD تمسكها، BOMB متدوسش عليها).
   - NoteDef: وصف النوتة "كبيانات ثابتة" جوه الـ pattern: وقتها بالـ ms،
     الحارة (0..3)، النوع، وطول الـ hold (len) بالـ ms.
   - Note: نسخة وقت التشغيل من NoteDef + حالتها (اتضربت؟ اتمسكت؟ ...).
   - Double note = ببساطة نوتتين TAP ليهم نفس الـ time وحارتين مختلفتين.
   - Pattern: اسم + سرعة النزول (pixels لكل ms) + pointer للـ array وعدده.
   ========================================================================== */
enum NoteType { TAP = 0, HOLD = 1, BOMB = 2 };

struct NoteDef {
    int time;   // الوقت اللي لازم النوتة تلمس فيه الـ hit line (ms من بداية الأغنية)
    int lane;   // 0=D  1=F  2=J  3=K
    int type;   // NoteType
    int len;    // طول الـ hold بالـ ms (0 لو مش hold)
};

struct Note {
    NoteDef d;
    bool handled;    // خلصنا حكمنا عليها (اتضربت أو اتفوتت)
    bool missed;     // اتفوتت
    bool holding;    // الـ hold شغال دلوقتي
    bool done;       // الـ hold اتكمل أو اتكسر
    float holdAcc;   // كسور النقط المتجمعة من الـ hold
};

struct Pattern {
    const char*    name;
    float          speed;   // px / ms  -> النوتة بتقطع speed بكسل كل مللي ثانية
    const NoteDef* notes;
    int            count;
};

/* ==========================================================================
   SECTION 3 : Pattern Data
   --------------------------------------------------------------------------
   الـ patterns متخزنة كـ arrays عادية. كل سطر = نوتة: {time, lane, type, len}.
   عشان نكتب أسرع عملنا macros:
      T(time,lane)        نوتة TAP
      H(time,lane,len)    نوتة HOLD طولها len ms
      B(time,lane)        BOMB
      DBL(time,l1,l2)     Double note (نوتتين مع بعض في حارتين)
   لتعديل الأغنية: زوّد/امسح/غيّر سطور في الـ arrays دي (لازم ترتبهم
   بالوقت من الأصغر للأكبر). الصعوبة بتزيد بـ: سرعة أكبر + نوتات أقرب
   في الوقت + hold و double و bomb أكتر.
   ========================================================================== */
#define T(t,l)      {t, l, TAP,  0}
#define H(t,l,len)  {t, l, HOLD, len}
#define B(t,l)      {t, l, BOMB, 0}
#define DBL(t,a,b)  {t, a, TAP, 0}, {t, b, TAP, 0}

// Pattern 1 : EASY  - كل 500ms نوتة تقريبا، سرعة بطيئة
static const NoteDef PATTERN_EASY[] = {
    T(2000,0), T(2500,1), T(3000,2), T(3500,3),
    T(4000,1), T(4500,2), DBL(5000,0,3), T(5500,1),
    H(6000,2,1000), T(7500,0), B(7750,3), T(8000,3),
    T(8500,2), DBL(9000,1,2), T(9500,0), H(10000,3,1000),
    T(11500,1), T(12000,2), DBL(12500,0,3), T(13000,1),
    T(13500,2), T(14000,3), DBL(14500,1,2), T(15000,0)
};

// Pattern 2 : MEDIUM - كل 400ms، سرعة أعلى، bombs و holds أكتر
static const NoteDef PATTERN_MEDIUM[] = {
    T(2000,0), T(2400,1), T(2800,2), T(3200,3), T(3600,2), T(4000,1),
    DBL(4400,0,2), DBL(4800,1,3), T(5200,0), B(5400,2), T(5600,3),
    H(6000,1,800), H(6000,3,800), T(7200,2), T(7600,1), T(8000,0),
    B(8200,1), DBL(8400,2,3), T(8800,1), T(9200,0), T(9600,1),
    H(10000,2,1200), T(10400,0), T(10800,3), DBL(11600,0,1),
    T(12000,2), T(12400,3), B(12600,0), T(12800,1), DBL(13200,2,3),
    T(13600,1), T(14000,0), H(14400,3,800), T(15600,1), DBL(16000,0,3),
    T(16400,2), T(16800,1), T(17200,0)
};

// Pattern 3 : HARD - كل 300ms أو أقل، أسرع سرعة، كل الأنواع
static const NoteDef PATTERN_HARD[] = {
    T(2000,0), T(2300,1), T(2600,2), T(2900,3), T(3200,2), T(3500,1),
    T(3800,0), DBL(4100,1,3), DBL(4400,0,2), T(4700,3), T(5000,2),
    B(5150,1), T(5300,1), T(5600,0), H(5900,2,900), T(6200,0),
    T(6500,1), T(7100,3), DBL(7400,0,1), DBL(7700,2,3), B(7850,0),
    T(8000,1), T(8300,2), T(8600,3), H(8900,0,1200), H(9200,3,900),
    T(10400,1), T(10700,2), DBL(11000,0,3), B(11150,1), T(11300,1),
    T(11600,2), T(11900,0), T(12200,3), DBL(12500,1,2), DBL(12800,0,3),
    T(13100,1), T(13400,2), T(13700,3), H(14000,1,1000), T(14300,3),
    T(14600,2), T(15200,0), DBL(15500,1,3), B(15650,2), T(15800,2),
    DBL(16100,0,2), T(16400,1), T(16700,3), DBL(17000,0,3), T(17300,1),
    T(17600,2), DBL(17900,1,2), T(18200,0), T(18500,3), DBL(18800,0,3)
};

static const Pattern PATTERNS[3] = {
    { "EASY",   0.35f, PATTERN_EASY,   (int)(sizeof(PATTERN_EASY)   / sizeof(NoteDef)) },
    { "MEDIUM", 0.50f, PATTERN_MEDIUM, (int)(sizeof(PATTERN_MEDIUM) / sizeof(NoteDef)) },
    { "HARD",   0.65f, PATTERN_HARD,   (int)(sizeof(PATTERN_HARD)   / sizeof(NoteDef)) }
};

/* ==========================================================================
   SECTION 4 : Global Game State
   --------------------------------------------------------------------------
   كل حاجة بتتغير أثناء اللعب متخزنة هنا. GLUT callbacks مبتاخدش parameters
   عن حالة اللعبة، فبنستخدم global variables (ده طبيعي في مشاريع GLUT).
   - state: أنهي شاشة ظاهرة دلوقتي (قايمة، لعب، pause، نتيجة).
   - songTime: وقت الأغنية الحالي بالـ ms. ده "الساعة" اللي كل حاجة بتتحسب منها.
   - lastTick: آخر قيمة لـ glutGet(GLUT_ELAPSED_TIME) (الوقت الحقيقي من أول
     تشغيل البرنامج بالـ ms) عشان نعرف عدّى كام ms من الـ tick اللي فات.
   ========================================================================== */
enum GameState { STATE_MENU, STATE_PLAYING, STATE_PAUSED, STATE_RESULT };

GameState state = STATE_MENU;
int   curPattern = 0;
std::vector<Note> notes;       // نوتات الـ pattern الحالي (نسخة قابلة للتعديل)

float songTime = 0;            // ms
int   lastTick = 0;            // ms (real clock)
int   lastNoteTime = 0;

int   score = 0, combo = 0, maxCombo = 0;
int   cntPerfect = 0, cntGood = 0, cntMiss = 0, cntBomb = 0;
int   totalNotes = 0;          // عدد النوتات اللي ينفع تتضرب (من غير bombs)
float health = HEALTH_START;
bool  failed = false;
int   bestScore[3] = {0, 0, 0};

bool  keyDown[NUM_LANES] = {false, false, false, false};
const char LANE_KEYS[NUM_LANES] = {'D', 'F', 'J', 'K'};
// ألوان الحارات (R,G,B)
const float LANE_COL[NUM_LANES][3] = {
    {0.95f, 0.25f, 0.30f}, {0.25f, 0.85f, 0.35f},
    {0.25f, 0.55f, 0.98f}, {0.98f, 0.85f, 0.20f}
};

// مؤثرات بصرية
float laneFlash[NUM_LANES] = {0, 0, 0, 0};   // 1 -> 0 بعد ضغطة المفتاح
float hitFx[NUM_LANES]     = {0, 0, 0, 0};   // 1 -> 0 حلقة بتكبر على الـ hit line
float hitFxCol[NUM_LANES][3];
char  popupText[32] = "";                    // PERFECT / GOOD / MISS ...
float popupLife = 0;                         // 1 -> 0
float popupCol[3] = {1, 1, 1};

/* ==========================================================================
   SECTION 5 : Drawing Helpers
   --------------------------------------------------------------------------
   دوال صغيرة بنعيد استخدامها في الرسم.
   - glColor4f(r,g,b,a): بيحدد اللون الحالي (a = الشفافية، محتاجين blending).
   - glBegin(GL_QUADS) ... glVertex2f ... glEnd(): بيرسم مستطيل من 4 نقط.
   - glBegin(GL_TRIANGLE_FAN/GL_LINE_LOOP): لرسم دايرة من نقط على محيطها
       x = cx + r*cos(a) ,  y = cy + r*sin(a)
   - glRasterPos2f(x,y) + glutBitmapCharacter: بيحط الكتابة (bitmap font)
     عند الموقع ده. glutBitmapLength بيقيس عرض النص عشان نعمل centering.
   ========================================================================== */
void drawRect(float x, float y, float w, float h, float r, float g, float b, float a = 1.0f)
{
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);                 // 4 vertices = مستطيل، من تحت شمال بعكس عقارب الساعة
        glVertex2f(x,     y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x,     y + h);
    glEnd();
}

void drawRectOutline(float x, float y, float w, float h, float r, float g, float b, float a = 1.0f)
{
    glColor4f(r, g, b, a);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x, y); glVertex2f(x + w, y);
        glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

void drawCircle(float cx, float cy, float rad, bool filled, float r, float g, float b, float a)
{
    glColor4f(r, g, b, a);
    glBegin(filled ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
    for (int i = 0; i < 40; i++) {
        float ang = 2.0f * 3.14159265f * i / 40.0f;      // زاوية بالراديان
        glVertex2f(cx + rad * cosf(ang), cy + rad * sinf(ang));
    }
    glEnd();
}

void drawText(float x, float y, const char* s, void* font, float r, float g, float b, bool center = false)
{
    if (center) x -= glutBitmapLength(font, (const unsigned char*)s) / 2.0f;
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (const char* c = s; *c; c++) glutBitmapCharacter(font, *c);
}

float laneCenterX(int lane) { return LANE_X0 + lane * LANE_W + LANE_W / 2.0f; }

/* ==========================================================================
   SECTION 6 : Game Logic
   --------------------------------------------------------------------------
   السيكشن ده قلب اللعبة، ومفيهوش رسم. مفيش دوال gl* هنا (الفصل ده مقصود:
   منطق منفصل عن الرسم).

   (أ) معادلة الوقت والمكان (أهم معادلة في المشروع):
        y(note) = HIT_Y + (note.time - songTime) * speed
     - لو note.time - songTime = 0 -> y = HIT_Y (النوتة على الخط بالظبط).
     - لو النوتة لسه بعد 1000ms وspeed = 0.5 px/ms -> y = HIT_Y + 500 (فوق الخط).
     - بعد ما الوقت يعدي، الفرق يبقى سالب والنوتة تنزل تحت الخط.
     المكان بيتحسب من "الوقت" مش من عدد الفريمات، فلو الجهاز بطيء النوتة
     بتوصل في نفس اللحظة (بس الحركة مش smooth).

   (ب) Hit judgement:  diff = note.time - songTime  (بالـ ms)
        |diff| <= 50  -> PERFECT (100 نقطة * multiplier)
        |diff| <= 100 -> GOOD    (50  نقطة * multiplier)
        النوتة عدّت بعد GOOD_WINDOW من غير ضغط -> MISS

   (ج) Combo multiplier:
        multiplier = min(4, 1 + combo / 10)
        combo 0-9 -> x1 | 10-19 -> x2 | 20-29 -> x3 | 30+ -> x4
        النقط = base * multiplier. أي MISS أو bomb بيرجّع الـ combo لصفر.

   (د) Health: PERFECT +3، GOOD +1.5، MISS -8، BOMB -15، (محصورة بين 0 و100).
        لو وصلت 0 -> الأغنية fail.

   (هـ) Accuracy = (PERFECT*100 + GOOD*50) / (totalNotes*100) * 100
        Rank: S >= 95% | A >= 85% | B >= 70% | غير كده C
   ========================================================================== */
int multiplier() { int m = 1 + combo / 10; return m > 4 ? 4 : m; }

void clampHealth()
{
    if (health > 100.0f) health = 100.0f;
    if (health < 0.0f)   health = 0.0f;
}

void showPopup(const char* txt, float r, float g, float b)
{
    strncpy(popupText, txt, sizeof(popupText) - 1);
    popupText[sizeof(popupText) - 1] = 0;
    popupLife = 1.0f;
    popupCol[0] = r; popupCol[1] = g; popupCol[2] = b;
}

// الـ best score بيتحفظ في ملف نصي عشان يفضل بعد قفل البرنامج
void loadBest()
{
    FILE* f = fopen("rhythm_best.txt", "r");
    if (!f) return;
    if (fscanf(f, "%d %d %d", &bestScore[0], &bestScore[1], &bestScore[2]) != 3) {
        bestScore[0] = bestScore[1] = bestScore[2] = 0;
    }
    fclose(f);
}

void saveBest()
{
    FILE* f = fopen("rhythm_best.txt", "w");
    if (!f) return;
    fprintf(f, "%d %d %d\n", bestScore[0], bestScore[1], bestScore[2]);
    fclose(f);
}

// بيبدأ الأغنية من الأول (بنستخدمها في start و في R)
void startSong(int patternIndex)
{
    curPattern = patternIndex;
    const Pattern& p = PATTERNS[curPattern];
    notes.clear();
    totalNotes = 0;
    lastNoteTime = 0;
    for (int i = 0; i < p.count; i++) {
        Note n;
        n.d = p.notes[i];
        n.handled = n.missed = n.holding = n.done = false;
        n.holdAcc = 0;
        notes.push_back(n);
        if (n.d.type != BOMB) totalNotes++;
        int endT = n.d.time + n.d.len;
        if (endT > lastNoteTime) lastNoteTime = endT;
    }
    songTime = 0;
    score = combo = maxCombo = 0;
    cntPerfect = cntGood = cntMiss = cntBomb = 0;
    health = HEALTH_START;
    failed = false;
    popupLife = 0;
    for (int i = 0; i < NUM_LANES; i++) { laneFlash[i] = 0; hitFx[i] = 0; keyDown[i] = false; }
    lastTick = glutGet(GLUT_ELAPSED_TIME);
    state = STATE_PLAYING;
}

void registerMiss()
{
    cntMiss++;
    combo = 0;
    health += HEALTH_MISS;
    clampHealth();
    showPopup("MISS", 1.0f, 0.3f, 0.3f);
}

void registerHit(int lane, bool perfect)
{
    if (perfect) { cntPerfect++; score += PERFECT_POINTS * multiplier(); health += HEALTH_PERFECT; }
    else         { cntGood++;    score += GOOD_POINTS    * multiplier(); health += HEALTH_GOOD; }
    combo++;
    if (combo > maxCombo) maxCombo = combo;
    clampHealth();
    // مؤثر على الـ hit line بنفس لون الحارة
    hitFx[lane] = 1.0f;
    for (int c = 0; c < 3; c++) hitFxCol[lane][c] = LANE_COL[lane][c];
    if (perfect) showPopup("PERFECT", 1.0f, 0.95f, 0.4f);
    else         showPopup("GOOD",    0.4f, 0.9f,  1.0f);
}

// الوقت الحالي بدقة: songTime اتحدّث آخر tick، فبنزود عليه الـ ms اللي عدّت
// من وقتها. ده بيخلي دقة الضغطة أحسن من 16ms (دقة الـ timer).
float currentSongTime()
{
    if (state != STATE_PLAYING) return songTime;
    return songTime + (float)(glutGet(GLUT_ELAPSED_TIME) - lastTick);
}

// اللاعب داس مفتاح حارة lane: دور على أقرب نوتة غير محكوم عليها جوه الـ GOOD window
void onLanePress(int lane)
{
    laneFlash[lane] = 1.0f;                      // flash للحارة
    float now = currentSongTime();
    int best = -1;
    float bestAbs = 1e9f;
    for (size_t i = 0; i < notes.size(); i++) {
        const Note& n = notes[i];
        if (n.d.lane != lane || n.handled) continue;
        float diff = fabsf((float)n.d.time - now);
        if (diff <= GOOD_WINDOW && diff < bestAbs) { best = (int)i; bestAbs = diff; }
    }
    if (best < 0) return;                        // ضغطة في الفاضي: مفيش عقاب

    Note& n = notes[best];
    n.handled = true;
    if (n.d.type == BOMB) {                      // داس على bomb -> penalty
        cntBomb++;
        combo = 0;
        score -= BOMB_PENALTY; if (score < 0) score = 0;
        health += HEALTH_BOMB; clampHealth();
        hitFx[lane] = 1.0f;
        hitFxCol[lane][0] = 1; hitFxCol[lane][1] = 0.2f; hitFxCol[lane][2] = 0.2f;
        showPopup("BOMB!", 1.0f, 0.2f, 0.2f);
        return;
    }
    registerHit(lane, bestAbs <= PERFECT_WINDOW);
    if (n.d.type == HOLD) n.holding = true;      // لسه مستني المفتاح يفضل مضغوط
}

void finishSong()
{
    state = STATE_RESULT;
    if (!failed && score > bestScore[curPattern]) {
        bestScore[curPattern] = score;
        saveBest();
    }
}

float accuracyPercent()
{
    if (totalNotes == 0) return 0.0f;
    return (cntPerfect * 100.0f + cntGood * 50.0f) / (totalNotes * 100.0f) * 100.0f;
}

char rankLetter()
{
    if (failed) return 'C';
    float a = accuracyPercent();
    if (a >= 95.0f) return 'S';
    if (a >= 85.0f) return 'A';
    if (a >= 70.0f) return 'B';
    return 'C';
}

/* ==========================================================================
   SECTION 7 : Update (Timer)
   --------------------------------------------------------------------------
   glutTimerFunc(ms, func, value): بتقول لـ GLUT "نادي func بعد ms مللي ثانية".
   مرة واحدة بس، فجوه func بنعيد تسجيل نفسها (timerCallback) عشان تبقى loop
   ثابتة كل TICK_MS = 16ms.
   مهم: الـ timer مش مضمون يتنادي كل 16ms بالظبط. عشان كده مبنزودش
   "16" على الوقت. بنقيس الوقت الحقيقي بـ glutGet(GLUT_ELAPSED_TIME)
   ونحسب dt = now - lastTick. وبعدين  songTime += dt.
   النتيجة: حتى لو الفريمات بطيئة، النوتات بتوصل في وقتها الصح (frame-rate
   independent). وحدّينا dt بـ 100ms عشان لو الويندو اتسحبت متحصلش قفزة.
   glutPostRedisplay() بتطلب من GLUT ينادي display() تاني.
   ========================================================================== */
void updateGame(float dt)
{
    songTime += dt;

    for (size_t i = 0; i < notes.size(); i++) {
        Note& n = notes[i];

        // 1) نوتة عدّت الـ GOOD window من غير ما حد يدوس عليها
        if (!n.handled && songTime - n.d.time > GOOD_WINDOW) {
            n.handled = true;
            if (n.d.type != BOMB) { n.missed = true; registerMiss(); }
            // BOMB اللي عدّت من غير ضغط = تصرف صح، مفيش عقاب
        }

        // 2) hold شغال: نقط بتزيد طول ما المفتاح مضغوط
        if (n.holding) {
            int endT = n.d.time + n.d.len;
            if (keyDown[n.d.lane]) {
                n.holdAcc += dt * HOLD_RATE * multiplier();
                int whole = (int)n.holdAcc;          // ناخد الجزء الصحيح بس
                score += whole;
                n.holdAcc -= whole;
            }
            if (songTime >= endT) {                  // وصل لآخر الـ hold
                n.holding = false; n.done = true;
                if (keyDown[n.d.lane]) { score += HOLD_COMPLETE_BONUS * multiplier(); showPopup("HOLD!", 0.8f, 1.0f, 0.6f); }
            } else if (!keyDown[n.d.lane]) {         // سيب المفتاح بدري
                n.holding = false; n.done = true;
                if (endT - songTime > HOLD_RELEASE_TOLERANCE) {
                    combo = 0; health += -4.0f; clampHealth();
                    showPopup("DROPPED", 1.0f, 0.5f, 0.2f);
                }
            }
        }
    }

    // تخفيف المؤثرات البصرية مع الوقت (dt بالـ ms)
    for (int l = 0; l < NUM_LANES; l++) {
        laneFlash[l] -= dt * 0.005f; if (laneFlash[l] < 0) laneFlash[l] = 0;
        hitFx[l]     -= dt * 0.004f; if (hitFx[l] < 0) hitFx[l] = 0;
    }
    popupLife -= dt * 0.0015f; if (popupLife < 0) popupLife = 0;

    if (health <= 0.0f) { failed = true; finishSong(); return; }
    if (songTime > lastNoteTime + END_PADDING_MS) finishSong();
}

void timerCallback(int)
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (float)(now - lastTick);
    lastTick = now;
    if (dt > 100.0f) dt = 100.0f;

    if (state == STATE_PLAYING) updateGame(dt);   // pause/menu/result: الوقت واقف
    glutPostRedisplay();
    glutTimerFunc(TICK_MS, timerCallback, 0);     // نسجّل نفسنا تاني
}

/* ==========================================================================
   SECTION 8 : Rendering
   --------------------------------------------------------------------------
   display() بتتنادي كل ما نطلب glutPostRedisplay().
   الترتيب (painter's algorithm: اللي بيترسم بعد بيبقى فوق):
     glClear(GL_COLOR_BUFFER_BIT)  -> امسح الشاشة
     الحارات + flash -> الخط الأبيض -> النوتات -> مؤثر الضرب -> الأزرار -> HUD
     glutSwapBuffers()             -> double buffering: بنرسم على buffer
                                      مخفي وبعدين نبدّله، عشان مفيش flicker.
   glEnable(GL_BLEND) + glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)
   بيخلوا قيمة alpha في glColor4f تشتغل (شفافية للـ flash والـ fade).
   أماكن النوتات: بنطبق معادلة السيكشن 6:  y = HIT_Y + (time - songTime)*speed.
   الـ HOLD بيتحسم كعمود طويل من y بتاع البداية لـ y بتاع النهاية.
   glPushMatrix/glTranslatef/glPopMatrix: بنستخدمهم في الحلقة (hit effect)
   عشان نرسمها حوالين نقطة (0,0) وننقلها للمكان الصح.
   ========================================================================== */
void drawLanes()
{
    for (int l = 0; l < NUM_LANES; l++) {
        float x = LANE_X0 + l * LANE_W;
        const float* c = LANE_COL[l];
        drawRect(x, 0, LANE_W, WIN_H, c[0] * 0.18f, c[1] * 0.18f, c[2] * 0.18f);        // خلفية الحارة
        if (laneFlash[l] > 0)                                                            // flash عند الضغط
            drawRect(x, HIT_Y, LANE_W, WIN_H - HIT_Y, c[0], c[1], c[2], laneFlash[l] * 0.35f);
        drawRectOutline(x, 0, LANE_W, WIN_H, 0.35f, 0.35f, 0.4f);
    }
    // الخط الأبيض (hit line)
    drawRect(LANE_X0, HIT_Y - 2, LANE_W * NUM_LANES, 4, 1, 1, 1);
}

void drawNote(const Note& n, float speed)
{
    if (n.d.type == HOLD && n.done) return;
    if (n.d.type != HOLD && n.handled && !n.missed) return;   // اتضربت: تختفي
    if (n.d.type == BOMB && n.handled) return;
    if (n.missed && songTime - n.d.time > GOOD_WINDOW + 400) return;

    float cx = laneCenterX(n.d.lane);
    float yHead = HIT_Y + (n.d.time - songTime) * speed;      // المعادلة
    float a = n.missed ? 0.35f : 1.0f;
    const float* c = LANE_COL[n.d.lane];

    if (n.d.type == HOLD) {
        float yTail = HIT_Y + (n.d.time + n.d.len - songTime) * speed;
        float yBot = n.holding ? HIT_Y : yHead;               // وهو ماسكها الجزء السفلي يثبت على الخط
        if (yBot > WIN_H + 100 || yTail < -100) return;
        drawRect(cx - 18, yBot, 36, yTail - yBot, c[0], c[1], c[2], 0.55f * a);   // الجسم
        drawRectOutline(cx - 18, yBot, 36, yTail - yBot, 1, 1, 1, 0.8f * a);
        drawRect(cx - NOTE_SIZE / 2, yBot - NOTE_SIZE / 2, NOTE_SIZE, NOTE_SIZE, c[0], c[1], c[2], a); // الرأس
        drawRectOutline(cx - NOTE_SIZE / 2, yBot - NOTE_SIZE / 2, NOTE_SIZE, NOTE_SIZE, 1, 1, 1, a);
        return;
    }
    if (yHead > WIN_H + 100 || yHead < -100) return;          // culling: مش بنرسم اللي برا الشاشة
    float x0 = cx - NOTE_SIZE / 2, y0 = yHead - NOTE_SIZE / 2;
    if (n.d.type == BOMB) {
        drawRect(x0, y0, NOTE_SIZE, NOTE_SIZE, 0.12f, 0.12f, 0.12f, a);
        drawRectOutline(x0, y0, NOTE_SIZE, NOTE_SIZE, 1, 0.1f, 0.1f, a);
        glColor4f(1, 0.1f, 0.1f, a);
        glBegin(GL_LINES);                                    // علامة X
            glVertex2f(x0 + 12, y0 + 12); glVertex2f(x0 + NOTE_SIZE - 12, y0 + NOTE_SIZE - 12);
            glVertex2f(x0 + 12, y0 + NOTE_SIZE - 12); glVertex2f(x0 + NOTE_SIZE - 12, y0 + 12);
        glEnd();
    } else {
        drawRect(x0, y0, NOTE_SIZE, NOTE_SIZE, c[0], c[1], c[2], a);
        drawRectOutline(x0, y0, NOTE_SIZE, NOTE_SIZE, 1, 1, 1, a);
    }
}

void drawHitEffects()
{
    for (int l = 0; l < NUM_LANES; l++) {
        if (hitFx[l] <= 0) continue;
        float t = 1.0f - hitFx[l];                 // 0 -> 1 مع الوقت
        glPushMatrix();
        glTranslatef(laneCenterX(l), HIT_Y, 0);    // انقل نقطة الأصل لمركز الحارة على الخط
        drawCircle(0, 0, 20 + 45 * t, false, hitFxCol[l][0], hitFxCol[l][1], hitFxCol[l][2], hitFx[l]);
        drawCircle(0, 0, 14 * hitFx[l], true, 1, 1, 1, hitFx[l] * 0.8f);
        glPopMatrix();
    }
}

void drawKeyButtons()
{
    for (int l = 0; l < NUM_LANES; l++) {
        float x = LANE_X0 + l * LANE_W + 10;
        const float* c = LANE_COL[l];
        float k = keyDown[l] ? 1.0f : 0.25f;       // مضغوط = ساطع
        drawRect(x, 30, LANE_W - 20, 70, c[0] * k, c[1] * k, c[2] * k);
        drawRectOutline(x, 30, LANE_W - 20, 70, 1, 1, 1, keyDown[l] ? 1.0f : 0.5f);
        char s[2] = { LANE_KEYS[l], 0 };
        drawText(laneCenterX(l), 55, s, GLUT_BITMAP_TIMES_ROMAN_24, 1, 1, 1, true);
    }
}

void drawHUD()
{
    char buf[64];
    sprintf(buf, "SCORE %d", score);
    drawText(10, WIN_H - 30, buf, GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
    sprintf(buf, "COMBO %d", combo);
    drawText(10, WIN_H - 60, buf, GLUT_BITMAP_HELVETICA_18, 1, 1, 0.5f);
    sprintf(buf, "x%d", multiplier());
    drawText(10, WIN_H - 90, buf, GLUT_BITMAP_TIMES_ROMAN_24, 1, 0.7f, 0.2f);
    sprintf(buf, "%s", PATTERNS[curPattern].name);
    drawText(WIN_W - 10 - glutBitmapLength(GLUT_BITMAP_HELVETICA_18, (const unsigned char*)buf), WIN_H - 30,
             buf, GLUT_BITMAP_HELVETICA_18, 0.8f, 0.8f, 0.8f);

    // Groove / health bar عمودي على اليمين
    float bx = 520, by = 200, bw = 30, bh = 400;
    drawRect(bx, by, bw, bh, 0.15f, 0.15f, 0.15f);
    float hf = health / 100.0f;
    float r = 1.0f - hf, g = hf;                   // أحمر لما قليل، أخضر لما كتير
    drawRect(bx, by, bw, bh * hf, r, g, 0.1f);
    drawRectOutline(bx, by, bw, bh, 1, 1, 1);
    drawText(bx + bw / 2, by - 20, "GROOVE", GLUT_BITMAP_HELVETICA_12, 1, 1, 1, true);

    if (popupLife > 0)
        drawText(laneCenterX(1) + LANE_W / 2, HIT_Y + 110 + (1 - popupLife) * 30, popupText,
                 GLUT_BITMAP_TIMES_ROMAN_24, popupCol[0], popupCol[1], popupCol[2], true);
}

void drawMenu()
{
    drawText(WIN_W / 2, 650, "RHYTHM LANES", GLUT_BITMAP_TIMES_ROMAN_24, 1, 1, 1, true);
    for (int i = 0; i < 3; i++) {
        char buf[96];
        sprintf(buf, "%d  -  %s   (best %d)", i + 1, PATTERNS[i].name, bestScore[i]);
        float k = (i == curPattern) ? 1.0f : 0.5f;
        drawText(WIN_W / 2, 560 - i * 40, buf, GLUT_BITMAP_HELVETICA_18, k, k, 0.3f, true);
    }
    drawText(WIN_W / 2, 400, "Press 1 / 2 / 3 to choose, ENTER or SPACE to start", GLUT_BITMAP_HELVETICA_18, 1, 1, 1, true);
    drawText(WIN_W / 2, 360, "Keys:  D   F   J   K", GLUT_BITMAP_HELVETICA_18, 0.8f, 0.9f, 1, true);
    drawText(WIN_W / 2, 330, "Hold the key on long notes. Never press the black X bombs.", GLUT_BITMAP_HELVETICA_12, 0.8f, 0.8f, 0.8f, true);
    drawText(WIN_W / 2, 300, "P = pause   R = restart   ESC = quit", GLUT_BITMAP_HELVETICA_12, 0.8f, 0.8f, 0.8f, true);
}

void drawResult()
{
    char buf[96];
    drawRect(0, 0, WIN_W, WIN_H, 0, 0, 0, 0.8f);
    drawText(WIN_W / 2, 700, failed ? "SONG FAILED" : "SONG COMPLETE", GLUT_BITMAP_TIMES_ROMAN_24,
             failed ? 1.0f : 0.4f, failed ? 0.3f : 1.0f, 0.4f, true);
    char rk[2] = { rankLetter(), 0 };
    drawText(WIN_W / 2, 620, "RANK", GLUT_BITMAP_HELVETICA_18, 1, 1, 1, true);
    drawText(WIN_W / 2, 570, rk, GLUT_BITMAP_TIMES_ROMAN_24, 1, 0.85f, 0.2f, true);
    sprintf(buf, "Accuracy: %.1f %%", accuracyPercent());       drawText(WIN_W / 2, 500, buf, GLUT_BITMAP_HELVETICA_18, 1, 1, 1, true);
    sprintf(buf, "PERFECT: %d", cntPerfect);                    drawText(WIN_W / 2, 460, buf, GLUT_BITMAP_HELVETICA_18, 1, 0.95f, 0.4f, true);
    sprintf(buf, "GOOD: %d", cntGood);                          drawText(WIN_W / 2, 430, buf, GLUT_BITMAP_HELVETICA_18, 0.4f, 0.9f, 1, true);
    sprintf(buf, "MISS: %d", cntMiss);                          drawText(WIN_W / 2, 400, buf, GLUT_BITMAP_HELVETICA_18, 1, 0.3f, 0.3f, true);
    sprintf(buf, "Bombs hit: %d", cntBomb);                     drawText(WIN_W / 2, 370, buf, GLUT_BITMAP_HELVETICA_18, 1, 0.5f, 0.5f, true);
    sprintf(buf, "Max combo: %d", maxCombo);                    drawText(WIN_W / 2, 340, buf, GLUT_BITMAP_HELVETICA_18, 1, 1, 1, true);
    sprintf(buf, "Score: %d", score);                           drawText(WIN_W / 2, 300, buf, GLUT_BITMAP_HELVETICA_18, 1, 1, 1, true);
    sprintf(buf, "Best score (%s): %d", PATTERNS[curPattern].name, bestScore[curPattern]);
    drawText(WIN_W / 2, 270, buf, GLUT_BITMAP_HELVETICA_18, 1, 0.85f, 0.2f, true);
    drawText(WIN_W / 2, 200, "R = play again    M = menu    ESC = quit", GLUT_BITMAP_HELVETICA_12, 0.8f, 0.8f, 0.8f, true);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    if (state == STATE_MENU) {
        drawMenu();
    } else {
        drawLanes();
        for (size_t i = 0; i < notes.size(); i++) drawNote(notes[i], PATTERNS[curPattern].speed);
        drawHitEffects();
        drawKeyButtons();
        drawHUD();
        if (state == STATE_PAUSED) {
            drawRect(0, 0, WIN_W, WIN_H, 0, 0, 0, 0.6f);
            drawText(WIN_W / 2, 420, "PAUSED", GLUT_BITMAP_TIMES_ROMAN_24, 1, 1, 1, true);
            drawText(WIN_W / 2, 380, "P = resume    R = restart", GLUT_BITMAP_HELVETICA_18, 0.8f, 0.8f, 0.8f, true);
        }
        if (state == STATE_RESULT) drawResult();
    }
    glutSwapBuffers();
}

/* ==========================================================================
   SECTION 9 : Input
   --------------------------------------------------------------------------
   glutKeyboardFunc(f)    : f بتتنادي لما مفتاح "حرف" يتضغط (key, x, y).
   glutKeyboardUpFunc(f)  : بتتنادي لما يتساب. محتاجينها للـ hold notes.
   glutIgnoreKeyRepeat(1) : يمنع تكرار الضغطة التلقائي لما تمسك المفتاح،
                            عشان الـ hold ميتحسبش كضغطات كتير.
   بنحوّل الحرف لـ lane: d->0, f->1, j->2, k->3 (بنقبل small و capital).
   ========================================================================== */
int keyToLane(unsigned char k)
{
    switch (k) {
        case 'd': case 'D': return 0;
        case 'f': case 'F': return 1;
        case 'j': case 'J': return 2;
        case 'k': case 'K': return 3;
    }
    return -1;
}

void keyboardDown(unsigned char key, int, int)
{
    if (key == 27) exit(0);                                    // ESC

    if (state == STATE_MENU) {
        if (key >= '1' && key <= '3') curPattern = key - '1';
        if (key == 13 || key == ' ') startSong(curPattern);
        return;
    }
    if (key == 'r' || key == 'R') { startSong(curPattern); return; }
    if (state == STATE_RESULT) {
        if (key == 'm' || key == 'M') state = STATE_MENU;
        return;
    }
    if (key == 'p' || key == 'P') {
        if (state == STATE_PLAYING) state = STATE_PAUSED;
        else if (state == STATE_PAUSED) { state = STATE_PLAYING; lastTick = glutGet(GLUT_ELAPSED_TIME); }
        return;
    }
    int lane = keyToLane(key);
    if (lane >= 0) {
        keyDown[lane] = true;                                   // الزرار يتنور حتى في الـ pause
        if (state == STATE_PLAYING) onLanePress(lane);
    }
}

void keyboardUp(unsigned char key, int, int)
{
    int lane = keyToLane(key);
    if (lane >= 0) keyDown[lane] = false;
}

/* ==========================================================================
   SECTION 10 : Init & main
   --------------------------------------------------------------------------
   glutInit                : بيهيّئ GLUT ويقرا arguments الـ command line.
   glutInitDisplayMode     : GLUT_DOUBLE (double buffer) | GLUT_RGB (ألوان).
   glutInitWindowSize/Pos  : حجم ومكان الويندو.   glutCreateWindow: بيعملها.
   glClearColor            : لون الخلفية.
   glMatrixMode(GL_PROJECTION) + glLoadIdentity + glOrtho(l,r,b,t,-1,1):
       بيعمل إسقاط 2D متعامد: الـ x من 0 لـ 600 والـ y من 0 لـ 800، والأصل
       (0,0) تحت شمال. glViewport بتحدد الجزء من الويندو اللي بنرسم فيه.
   glutDisplayFunc / glutReshapeFunc / glutKeyboardFunc / glutTimerFunc:
       تسجيل الـ callbacks. glutMainLoop(): loop لا نهائية بتنادي الـ callbacks.
   ========================================================================== */
void reshape(int w, int h)
{
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WIN_W, 0, WIN_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_W, WIN_H);
    glutInitWindowPosition(200, 50);
    glutCreateWindow("Rhythm Lanes");

    glClearColor(0.04f, 0.04f, 0.08f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(2.0f);

    loadBest();
    glutIgnoreKeyRepeat(1);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    lastTick = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(TICK_MS, timerCallback, 0);

    glutMainLoop();
    return 0;
}
