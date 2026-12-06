#include "content_service.h"

#include <I18n.h>

#include <algorithm>

namespace {

struct ContentBand {
    uint8_t first_week;
    uint8_t last_week;
    StrId size;
    StrId weight;
    StrId baby;
    StrId mother;
    StrId advice;
    const char *baby_zh;
    const char *mother_zh;
    const char *advice_zh;
};

constexpr ContentBand kBands[] = {
    {1U, 3U, StrId::STR_PREG_SZ_EARLY_STAGE, StrId::STR_PREG_WT_TOO_EARLY, StrId::STR_PREG_B1_BABY, StrId::STR_PREG_B1_MOM, StrId::STR_PREG_B1_ADV,
     "孕周从末次月经第一天开始计算。", "此时可能还没有明显的孕期变化。", "记录确认日期，并保存医护联系方式。"},
    {4U, 8U, StrId::STR_PREG_SZ_VERY_SMALL, StrId::STR_PREG_WT_DEVELOPING, StrId::STR_PREG_B2_BABY, StrId::STR_PREG_B2_MOM, StrId::STR_PREG_B2_ADV,
     "脑、脊柱和早期器官结构开始形成。", "有些人可能出现疲劳或其他早孕期常见变化。",
     "规律休息，并遵循医护人员给出的计划。"},
    {9U, 12U, StrId::STR_PREG_SZ_EARLY_FETAL, StrId::STR_PREG_WT_GROWING, StrId::STR_PREG_B3_BABY, StrId::STR_PREG_B3_MOM, StrId::STR_PREG_B3_ADV,
     "四肢、眼睑和指甲等结构继续发育。", "常见的孕早期变化可能仍会持续。",
     "把想咨询的问题记在下次产检清单中。"},
    {13U, 16U, StrId::STR_PREG_SZ_RAPID, StrId::STR_PREG_WT_INCREASING, StrId::STR_PREG_B4_BABY, StrId::STR_PREG_B4_MOM, StrId::STR_PREG_B4_ADV,
     "骨骼逐渐变硬，听觉开始发育。", "精力和舒适感可能每天不同。", "在舒适范围内安排活动与休息。"},
    {17U, 20U, StrId::STR_PREG_SZ_DEFINED, StrId::STR_PREG_WT_INCREASING, StrId::STR_PREG_B5_BABY, StrId::STR_PREG_B5_MOM, StrId::STR_PREG_B5_ADV,
     "运动控制和消化系统继续发育。", "有些人会逐渐感受到胎动，时间存在个体差异。",
     "按计划产检，并记录新问题。"},
    {21U, 24U, StrId::STR_PREG_SZ_ACTIVE, StrId::STR_PREG_WT_ADDING_FAT, StrId::STR_PREG_B6_BABY, StrId::STR_PREG_B6_MOM, StrId::STR_PREG_B6_ADV,
     "胎动可能更有力，吸吮反射继续发育。", "体形和日常舒适度可能继续变化。",
     "留意自己的日常规律，有疑问时咨询医护人员。"},
    {25U, 28U, StrId::STR_PREG_SZ_ACTIVE, StrId::STR_PREG_WT_ADDING_FAT, StrId::STR_PREG_B7_BABY, StrId::STR_PREG_B7_MOM, StrId::STR_PREG_B7_ADV,
     "眼睑、肺和神经系统继续成熟。", "随着孕期推进，休息需求和舒适度可能变化。",
     "查看下一次产检和准备事项。"},
    {29U, 32U, StrId::STR_PREG_SZ_STEADY, StrId::STR_PREG_WT_ADDING_FAT, StrId::STR_PREG_B8_BABY, StrId::STR_PREG_B8_MOM, StrId::STR_PREG_B8_ADV,
     "伸展、踢动和对光线的反应继续发育。", "有些人可能更容易疲劳或感到身体负担。",
     "放慢日常节奏，并留出休息时间。"},
    {33U, 36U, StrId::STR_PREG_SZ_LATE, StrId::STR_PREG_WT_INCREASING, StrId::STR_PREG_B9_BABY, StrId::STR_PREG_B9_MOM, StrId::STR_PREG_B9_ADV,
     "骨骼继续变硬，头骨仍保持一定柔韧性。", "随着空间变化，睡眠和活动感受可能不同。",
     "把分娩准备事项集中记录在容易找到的位置。"},
    {37U, 40U, StrId::STR_PREG_SZ_TERM, StrId::STR_PREG_WT_CONTINUING, StrId::STR_PREG_B10_BABY, StrId::STR_PREG_B10_MOM, StrId::STR_PREG_B10_ADV,
     "肺、脑和神经系统继续完成最后阶段的成熟。", "孕晚期变化存在个体差异，请遵循个人产检计划。",
     "准备好医护联系方式和就诊安排。"},
};

}  // namespace

WeekContent pregnancy_content_for_week(int week)
{
    const int safe_week = std::max(1, std::min(40, week));
    const ContentBand *selected = &kBands[0];
    for (const ContentBand &band : kBands) {
        if (safe_week >= band.first_week && safe_week <= band.last_week) {
            selected = &band;
            break;
        }
    }
    return {
        static_cast<uint8_t>(safe_week), I18N.get(selected->size), I18N.get(selected->weight),
        I18N.get(selected->baby), I18N.get(selected->mother), I18N.get(selected->advice),
        selected->baby_zh, selected->mother_zh, selected->advice_zh,
    };
}
