// art.cpp — see art.h. The bitmaps come from src/panel/gen (img2c).
#include "panel/art.h"

#include "panel/gen/alarm.h"
#include "panel/gen/battery_0.h"
#include "panel/gen/battery_1.h"
#include "panel/gen/battery_2.h"
#include "panel/gen/battery_3.h"
#include "panel/gen/battery_low.h"
#include "panel/gen/battery_low_x3.h"
#include "panel/gen/bolt.h"
#include "panel/gen/bulb.h"
#include "panel/gen/check.h"
#include "panel/gen/check_x3.h"
#include "panel/gen/cross.h"
#include "panel/gen/cross_x3.h"
#include "panel/gen/down.h"
#include "panel/gen/ext_m_0.h"
#include "panel/gen/ext_m_1.h"
#include "panel/gen/ext_m_2.h"
#include "panel/gen/ext_m_3.h"
#include "panel/gen/ext_m_4.h"
#include "panel/gen/ext_m_5.h"
#include "panel/gen/ext_m_6.h"
#include "panel/gen/ext_m_7.h"
#include "panel/gen/ext_m_8.h"
#include "panel/gen/ext_m_9.h"
#include "panel/gen/ext_m_dash.h"
#include "panel/gen/ext_xl_0.h"
#include "panel/gen/ext_xl_1.h"
#include "panel/gen/ext_xl_2.h"
#include "panel/gen/ext_xl_3.h"
#include "panel/gen/ext_xl_4.h"
#include "panel/gen/ext_xl_5.h"
#include "panel/gen/ext_xl_6.h"
#include "panel/gen/ext_xl_7.h"
#include "panel/gen/ext_xl_8.h"
#include "panel/gen/ext_xl_9.h"
#include "panel/gen/ext_xl_dash.h"
#include "panel/gen/gear.h"
#include "panel/gen/left.h"
#include "panel/gen/right.h"
#include "panel/gen/selftest.h"
#include "panel/gen/speaker.h"
#include "panel/gen/star.h"
#include "panel/gen/up.h"
#include "panel/gen/warn.h"
#include "panel/gen/warn_x3.h"
#include "panel/gen/wifi.h"

namespace panel {
namespace art {

const core0::Bitmap up = kBmpUp;
const core0::Bitmap down = kBmpDown;
const core0::Bitmap left = kBmpLeft;
const core0::Bitmap right = kBmpRight;
const core0::Bitmap check = kBmpCheck;
const core0::Bitmap check_x3 = kBmpCheckX3;
const core0::Bitmap cross = kBmpCross;
const core0::Bitmap cross_x3 = kBmpCrossX3;
const core0::Bitmap warn = kBmpWarn;
const core0::Bitmap warn_x3 = kBmpWarnX3;
const core0::Bitmap battery_low = kBmpBatteryLow;
const core0::Bitmap battery_low_x3 = kBmpBatteryLowX3;
const core0::Bitmap bolt = kBmpBolt;
const core0::Bitmap battery_gauge[4] = {kBmpBattery0, kBmpBattery1, kBmpBattery2, kBmpBattery3};
const core0::Bitmap wifi = kBmpWifi;
const core0::Bitmap gear = kBmpGear;
const core0::Bitmap speaker = kBmpSpeaker;
const core0::Bitmap star = kBmpStar;
const core0::Bitmap selftest = kBmpSelftest;
const core0::Bitmap alarm = kBmpAlarm;
const core0::Bitmap bulb = kBmpBulb;
const core0::Bitmap* const kDigitsXl[11] = {&kBmpExtXl0, &kBmpExtXl1, &kBmpExtXl2, &kBmpExtXl3, &kBmpExtXl4, &kBmpExtXl5,
                                            &kBmpExtXl6, &kBmpExtXl7, &kBmpExtXl8, &kBmpExtXl9, &kBmpExtXlDash};
const core0::Bitmap* const kDigitsM[11] = {&kBmpExtM0, &kBmpExtM1, &kBmpExtM2, &kBmpExtM3, &kBmpExtM4, &kBmpExtM5,
                                           &kBmpExtM6, &kBmpExtM7, &kBmpExtM8, &kBmpExtM9, &kBmpExtMDash};

}  // namespace art
}  // namespace panel
