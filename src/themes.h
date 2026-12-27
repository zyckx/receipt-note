#pragma once

#include <iterator>

class QPainter;

namespace Paper {
struct Theme {
    const char *id, *name;
    unsigned int stock, ink, accent;
};

inline constexpr int perGroup = 8;
inline constexpr const char *groups[] = {"经典", "文具", "花园", "甜味", "风景", "票根", "和纸", "渐变", "夜景", "暗色"};

// Zero preserves the selected printer's original paper or ink.
inline constexpr Theme themes[] = {
    // 经典
    {"white", "白色", 0x000000, 0x000000, 0x000000},
    {"ivory", "复古白", 0xf7efdf, 0x000000, 0x000000},
    {"mint", "薄荷绿", 0xe6f5ed, 0x000000, 0x000000},
    {"pink-blue", "浅粉蓝字", 0xffe9f1, 0x234b85, 0x000000},
    {"blue-red", "浅蓝红字", 0xe9f5ff, 0x982f3e, 0x000000},
    {"purple-mint", "深紫薄荷字", 0x604a76, 0xb8f3d8, 0x000000},
    {"yellow", "奶油黄", 0xfff4ce, 0x000000, 0x000000},
    {"fog", "雾灰", 0xe7eaed, 0x344152, 0x000000},
    // 文具
    {"grid", "方格本", 0xf5fbff, 0x243b53, 0x4685c8},
    {"dot-grid", "点阵本", 0xfcf8ef, 0x483533, 0x9d7456},
    {"ruled", "蓝横线", 0xfffdf2, 0x233953, 0x5387b6},
    {"kraft", "牛皮纸", 0xe9c798, 0x4d2d20, 0x874828},
    {"ledger", "账簿", 0xebf4e1, 0x213c32, 0x438068},
    {"margin", "红边笺", 0xfff2e8, 0x532d33, 0xc74550},
    {"blueprint", "蓝图", 0x244b78, 0xedfaff, 0x9de7fa},
    {"staff", "五线谱", 0xf7f5ea, 0x302f3c, 0x585366},
    // 花园
    {"sakura", "樱花", 0xffe7ee, 0x68293f, 0xed89a4},
    {"daisy", "雏菊", 0xfffbe7, 0x514125, 0xe5a72c},
    {"sunflower", "向日葵", 0xfff2c5, 0x543314, 0xe9a321},
    {"tulip", "郁金香", 0xffeade, 0x692e2a, 0xe8675f},
    {"lavender", "薰衣草", 0xf1ebff, 0x473256, 0x9372bc},
    {"ginkgo", "银杏", 0xfcf0cc, 0x613b1d, 0xdc9727},
    {"clover", "四叶草", 0xe0f4de, 0x20442d, 0x54a669},
    {"bamboo", "青竹", 0xedf2d9, 0x254736, 0x50906b},
    // 甜味
    {"berry", "草莓", 0xffe8e4, 0x702839, 0xee565e},
    {"lemon", "柠檬", 0xfff9cb, 0x45471d, 0xecb920},
    {"cherry", "樱桃", 0xfce1e8, 0x641a3b, 0xc63b51},
    {"peach", "蜜桃", 0xffe5d5, 0x6c3628, 0xf58d74},
    {"avocado", "牛油果", 0xe9f3cd, 0x35441a, 0x83aa44},
    {"melon", "西瓜", 0xe3f8ec, 0x254934, 0xef6262},
    {"donut", "甜甜圈", 0xf6e5fc, 0x56234b, 0xd9789b},
    {"coffee", "咖啡", 0xf3e2cd, 0x4f3124, 0xa56c47},
    // 风景
    {"sky", "晴空", 0xdcf4ff, 0x163f63, 0x489ddc},
    {"rainbow", "彩虹", 0xfcf5f0, 0x513c58, 0xe47188},
    {"drizzle", "细雨", 0xe1ecf4, 0x244358, 0x4b85ad},
    {"pines", "雪松", 0xf0f9fc, 0x1c4648, 0x45888b},
    {"sunrise", "日出", 0xfff2cb, 0x5d3627, 0xf18a36},
    {"sunset", "夕霞", 0xffdfdf, 0x612d43, 0xed695b},
    {"surf", "海浪", 0xd2f3f1, 0x104753, 0x229caa},
    {"peaks", "远山", 0xe2efe8, 0x234741, 0x438374},
    // 票根
    {"airmail", "航空信", 0xfffaf0, 0x243c61, 0xc44238},
    {"metro", "地铁票", 0xe2f2ec, 0x163d40, 0x058e78},
    {"cinema", "电影票", 0xffdeb9, 0x60292a, 0xb6372b},
    {"concert", "演唱会", 0xefe3ff, 0x442467, 0x8448bf},
    {"museum", "博物馆", 0xf4ead9, 0x3d352b, 0x93632b},
    {"parcel", "快递单", 0xfbeecc, 0x342e29, 0xe38118},
    {"photo", "拍立得", 0xfffefa, 0x363b47, 0xeb6650},
    {"coupon", "兑换券", 0xffdcdd, 0x641e3a, 0xc42855},
    // 和纸
    {"seigaiha", "青海波", 0xe7f1fa, 0x253f65, 0x3d6d9e},
    {"ume", "梅花", 0xffeaf0, 0x64283d, 0xc2456b},
    {"uroko", "鱼鳞", 0xf4ebce, 0x4a3820, 0xa27929},
    {"shippo", "七宝", 0xe9f3eb, 0x244a47, 0x3c8269},
    {"gingham", "野餐格", 0xfff6e6, 0x5a2b22, 0xc04837},
    {"confetti", "彩纸屑", 0xf9f4ff, 0x442e4b, 0x8e5cb3},
    {"herringbone", "人字纹", 0xf0e7dc, 0x533a32, 0x93624d},
    {"ichimatsu", "市松格", 0xe2f3f2, 0x1a454d, 0x24808c},
    // 渐变
    {"sorbet", "橘子汽水", 0xfff4b9, 0x643128, 0xff9a76},
    {"lilac", "紫藤雾", 0xf0e2ff, 0x413464, 0x9baafd},
    {"lagoon", "玻璃海", 0xd5ffed, 0x174459, 0x6ebdf8},
    {"rosewater", "玫瑰水", 0xffdbe8, 0x693346, 0xffaf8d},
    {"matcha", "抹茶拿铁", 0xfff3d2, 0x354320, 0x96c986},
    {"cotton-candy", "棉花糖", 0xffe0fb, 0x533762, 0x83def2},
    {"honey", "蜂蜜琥珀", 0xfff4d7, 0x553621, 0xe6a253},
    {"opal", "蛋白石", 0xecf7ff, 0x344166, 0xb69afa},
    // 夜景
    {"orbit", "星轨", 0x192945, 0xf0f6ff, 0x82baff},
    {"moon", "弯月", 0x302947, 0xfff3d7, 0xffda86},
    {"saturn", "土星", 0x392542, 0xffe8df, 0xffa989},
    {"aurora", "极光", 0x103545, 0xe5fff9, 0x47f8bf},
    {"meteor", "流星", 0x272754, 0xf3f1ff, 0xb6a1ff},
    {"stars", "星座", 0x152d4a, 0xf2f6ff, 0x9addff},
    {"beacon", "灯塔", 0x173745, 0xfff3d8, 0xffc87d},
    {"skyline", "城市夜景", 0x29213d, 0xffeefd, 0xf698ce},
    // 暗色
    {"terminal", "终端绿", 0x102b24, 0xadffc0, 0x51ef8c},
    {"noir", "黑金", 0x231f1d, 0xf7e3b4, 0xd7aa62},
    {"cyber", "霓虹", 0x211d36, 0xf7ebff, 0xef64e0},
    {"circuit", "电路", 0x102b3a, 0xb5f6ff, 0x46ddec},
    {"velvet", "丝绒", 0x4e1c34, 0xffdadd, 0xf5979a},
    {"slate", "石墨", 0x2a3039, 0xf2f4fb, 0xb6c0d4},
    {"racer", "赛车", 0x271d21, 0xfff5ec, 0xff5547},
    {"film", "胶卷", 0x1c1b1d, 0xffecd1, 0xe3ae70},
};
static_assert(std::size(themes) == perGroup * std::size(groups));
void pattern(QPainter &p, int index, int width, int height);
} // namespace Paper
