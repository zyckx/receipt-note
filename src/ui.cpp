#include "ui.h"
#include <QPainterPath>
#include <QHash>
#include <QPixmapCache>

static int language = 0;
void setLanguage(const QString &code) {
    language = qMax(0, int(QStringList{"zh-CN", "zh-TW", "en", "ja"}.indexOf(code)));
}

QString label(const QString &zh) {
    if (!language)
        return zh;
    static const QHash<QString, QStringList> texts = {
        {"设置", {"設定", "Settings", "設定"}},
        {"皮肤", {"外觀", "Skin", "スキン"}},
        {"德系工业", {"德系工業", "Industrial", "インダストリアル"}},
        {"日系文具", {"日系文具", "Stationery", "文具"}},
        {"银铝极简", {"銀鋁極簡", "Silver", "シルバー"}},
        {"复古电子", {"復古電子", "Retro", "レトロ"}},
        {"海盐电台", {"海鹽電台", "Radio", "ラジオ"}},
        {"像素掌机", {"像素掌機", "Handheld", "ゲーム機"}},
        {"户外机能", {"戶外機能", "Field kit", "アウトドア"}},
        {"奶龙", {"奶龍", "Nailoong", "奶龍"}},
        {"打字机", {"打字機", "Typewriter", "タイプライター"}},
        {"关闭", {"關閉", "Close", "閉じる"}},
        {"语言", {"語言", "Language", "言語"}},
        {"呼出快捷键", {"叫出快捷鍵", "Global shortcut", "呼び出しキー"}},
        {"%1 已占用", {"%1 已被使用", "%1 is in use", "%1 は使用中です"}},
        {"机身颜色", {"機身顏色", "Machine color", "本体色"}},
        {"删除动画", {"刪除動畫", "Delete animation", "削除アニメーション"}},
        {"示例小票", {"範例小票", "Sample receipt", "サンプルメモ"}},
        {"整理照片", {"整理照片", "Sort photos", "写真を整理"}},
        {"买咖啡豆", {"買咖啡豆", "Buy coffee beans", "コーヒー豆を買う"}},
        {"取快递", {"取包裹", "Pick up a parcel", "荷物を受け取る"}},
        {"碎纸机", {"碎紙機", "Shredder", "シュレッダー"}},
        {"揉纸入桶", {"揉紙入桶", "Paper toss", "丸めてゴミ箱へ"}},
        {"纸飞机", {"紙飛機", "Paper plane", "紙飛行機"}},
        {"星尘消散", {"星塵消散", "Stardust", "星くず"}},
        {"奶龙吃票", {"奶龍吃票", "Hungry Nailoong", "奶龍がぱくり"}},
        {"显示日期时间", {"顯示日期時間", "Date and time", "日時を表示"}},
        {"显示条形码", {"顯示條碼", "Barcode", "バーコードを表示"}},
        {"始终置顶", {"總在最上層", "Always on top", "常に最前面"}},
        {"声音", {"音效", "Sounds", "効果音"}},
        {"打印与切纸", {"列印與切紙", "Print and cut", "印刷とカット"}},
        {"试听", {"試聽", "Play", "試聴"}},
        {"跟随皮肤", {"跟隨外觀", "Auto", "自動"}},
        {"热敏走纸", {"熱感走紙", "Thermal", "感熱紙"}},
        {"柔和胶辊", {"柔和膠輥", "Soft roller", "ローラー"}},
        {"精密伺服", {"精密伺服", "Servo", "サーボ"}},
        {"针式点阵", {"針式點陣", "Dot matrix", "ドット式"}},
        {"磁带走带", {"磁帶走帶", "Cassette", "カセット"}},
        {"像素脉冲", {"像素脈衝", "Pixel pulse", "電子パルス"}},
        {"重型棘轮", {"重型棘輪", "Ratchet", "ラチェット"}},
        {"捧腹大笑", {"捧腹大笑", "Belly laugh", "大笑い"}},
        {"机械打字", {"機械打字", "Typewriter", "タイプライター"}},
        {"小票宽度", {"小票寬度", "Paper width", "用紙幅"}},
        {"纸张", {"紙張", "Paper", "用紙"}},
        {"经典", {"經典", "Classics", "定番"}},
        {"文具", {"文具", "Notebook", "文具"}},
        {"花园", {"花園", "Garden", "花々"}},
        {"甜味", {"甜味", "Treats", "おやつ"}},
        {"风景", {"風景", "Scenery", "風景"}},
        {"票根", {"票根", "Tickets", "チケット"}},
        {"和纸", {"和紙", "Washi", "和紙"}},
        {"渐变", {"漸變", "Gradients", "グラデ"}},
        {"夜景", {"夜景", "Night", "夜景"}},
        {"暗色", {"暗色", "Dark", "ダーク"}},
        {"雾灰", {"霧灰", "Fog", "霧色"}},
        {"方格本", {"方格本", "Graph", "方眼"}},
        {"点阵本", {"點陣本", "Dots", "ドット"}},
        {"蓝横线", {"藍橫線", "Ruled", "横罫"}},
        {"牛皮纸", {"牛皮紙", "Kraft", "クラフト"}},
        {"账簿", {"帳簿", "Ledger", "帳簿"}},
        {"红边笺", {"紅邊箋", "Red margin", "赤罫"}},
        {"蓝图", {"藍圖", "Blueprint", "青写真"}},
        {"五线谱", {"五線譜", "Staves", "五線譜"}},
        {"樱花", {"櫻花", "Sakura", "桜"}},
        {"雏菊", {"雛菊", "Daisy", "デイジー"}},
        {"向日葵", {"向日葵", "Sunflower", "ひまわり"}},
        {"郁金香", {"鬱金香", "Tulip", "チューリップ"}},
        {"银杏", {"銀杏", "Ginkgo", "いちょう"}},
        {"四叶草", {"四葉草", "Clover", "四つ葉"}},
        {"青竹", {"青竹", "Bamboo", "青竹"}},
        {"草莓", {"草莓", "Strawberry", "いちご"}},
        {"柠檬", {"檸檬", "Lemon", "レモン"}},
        {"樱桃", {"櫻桃", "Cherry", "さくらんぼ"}},
        {"蜜桃", {"蜜桃", "Peach", "桃"}},
        {"牛油果", {"酪梨", "Avocado", "アボカド"}},
        {"西瓜", {"西瓜", "Melon", "すいか"}},
        {"甜甜圈", {"甜甜圈", "Donut", "ドーナツ"}},
        {"咖啡", {"咖啡", "Coffee", "コーヒー"}},
        {"晴空", {"晴空", "Blue sky", "青空"}},
        {"彩虹", {"彩虹", "Rainbow", "虹"}},
        {"细雨", {"細雨", "Drizzle", "小雨"}},
        {"雪松", {"雪松", "Pines", "雪の森"}},
        {"日出", {"日出", "Sunrise", "日の出"}},
        {"夕霞", {"夕霞", "Sunset", "夕焼け"}},
        {"海浪", {"海浪", "Surf", "波"}},
        {"远山", {"遠山", "Hills", "山並み"}},
        {"航空信", {"航空信", "Air mail", "航空便"}},
        {"地铁票", {"地鐵票", "Metro", "地下鉄"}},
        {"电影票", {"電影票", "Cinema", "映画"}},
        {"演唱会", {"演唱會", "Concert", "ライブ"}},
        {"博物馆", {"博物館", "Museum", "博物館"}},
        {"快递单", {"快遞單", "Parcel", "宅配便"}},
        {"拍立得", {"拍立得", "Instant", "チェキ"}},
        {"兑换券", {"兌換券", "Coupon", "引換券"}},
        {"青海波", {"青海波", "Ocean", "青海波"}},
        {"梅花", {"梅花", "Plum", "梅"}},
        {"鱼鳞", {"魚鱗", "Scales", "鱗"}},
        {"七宝", {"七寶", "Circles", "七宝"}},
        {"野餐格", {"野餐格", "Gingham", "ギンガム"}},
        {"彩纸屑", {"彩紙屑", "Confetti", "紙吹雪"}},
        {"人字纹", {"人字紋", "Chevron", "杉綾"}},
        {"市松格", {"市松格", "Checks", "市松"}},
        {"橘子汽水", {"橘子汽水", "Orange pop", "オレンジ"}},
        {"紫藤雾", {"紫藤霧", "Wisteria", "藤霞"}},
        {"玻璃海", {"玻璃海", "Lagoon", "ラグーン"}},
        {"玫瑰水", {"玫瑰水", "Rosewater", "ばら色"}},
        {"抹茶拿铁", {"抹茶拿鐵", "Matcha", "抹茶ラテ"}},
        {"棉花糖", {"棉花糖", "Candy", "綿あめ"}},
        {"蜂蜜琥珀", {"蜂蜜琥珀", "Honey", "はちみつ"}},
        {"蛋白石", {"蛋白石", "Opal", "オパール"}},
        {"星轨", {"星軌", "Star trails", "星の軌跡"}},
        {"弯月", {"彎月", "Crescent", "三日月"}},
        {"土星", {"土星", "Saturn", "土星"}},
        {"极光", {"極光", "Aurora", "オーロラ"}},
        {"流星", {"流星", "Meteors", "流れ星"}},
        {"星座", {"星座", "Stars", "星座"}},
        {"灯塔", {"燈塔", "Beacon", "灯台"}},
        {"城市夜景", {"城市夜景", "Skyline", "夜の街"}},
        {"终端绿", {"終端綠", "Terminal", "端末"}},
        {"黑金", {"黑金", "Gold", "黒金"}},
        {"霓虹", {"霓虹", "Neon", "ネオン"}},
        {"电路", {"電路", "Circuit", "回路"}},
        {"丝绒", {"絲絨", "Velvet", "ベルベット"}},
        {"石墨", {"石墨", "Graphite", "黒鉛"}},
        {"赛车", {"賽車", "Racing", "レース"}},
        {"胶卷", {"膠卷", "Film", "フィルム"}},
        {"字体", {"字型", "Typeface", "書体"}},
        {"正文字号", {"字號", "Text size", "文字サイズ"}},
        {"顶部装饰", {"頂部裝飾", "Decoration", "飾り"}},
        {"胶带颜色", {"膠帶顏色", "Tape color", "テープの色"}},
        {"贴纸颜色", {"貼紙顏色", "Sticker color", "シールの色"}},
        {"原色", {"原色", "Original", "オリジナル"}},
        {"雪白", {"雪白", "Snow", "スノー"}},
        {"黑色", {"黑色", "Black", "ブラック"}},
        {"薄荷绿", {"薄荷綠", "Mint", "ミント"}},
        {"粉色", {"粉色", "Pink", "ピンク"}},
        {"白色", {"白色", "White", "ホワイト"}},
        {"复古白", {"復古白", "Ivory", "アイボリー"}},
        {"奶油黄", {"奶油黃", "Butter", "クリーム"}},
        {"浅粉蓝字", {"淺粉藍字", "Blush / blue", "薄桃・青文字"}},
        {"浅蓝红字", {"淺藍紅字", "Blue / red", "水色・赤文字"}},
        {"深紫薄荷字", {"深紫薄荷字", "Purple / mint", "紫・ミント文字"}},
        {"热敏打印体", {"熱感列印體", "Thermal", "感熱印刷体"}},
        {"打字机体", {"打字機體", "Typewriter", "タイプライター"}},
        {"极简体", {"極簡體", "Clean", "シンプル"}},
        {"小", {"小", "Small", "小"}},
        {"标准", {"標準", "Standard", "標準"}},
        {"大", {"大", "Large", "大"}},
        {"无", {"無", "None", "なし"}},
        {"胶带", {"膠帶", "Tape", "テープ"}},
        {"花朵", {"花朵", "Flower", "花"}},
        {"圆贴", {"圓貼", "Circle", "丸"}},
        {"红色", {"紅色", "Red", "赤"}},
        {"鼠尾草绿", {"鼠尾草綠", "Sage", "セージ"}},
        {"灰色", {"灰色", "Grey", "グレー"}},
        {"蓝色", {"藍色", "Blue", "青"}},
        {"薰衣草", {"薰衣草", "Lavender", "ラベンダー"}},
        {"混合", {"混合", "Mixed", "混在"}},
        {"请输入…", {"請輸入…", "Type here…", "入力してください…"}},
        {"打印", {"列印", "Print", "印刷"}},
        {"编辑", {"編輯", "Edit", "編集"}},
        {"切纸", {"切紙", "Cut", "カット"}},
        {"作废", {"作廢", "Void", "取消"}},
        {"取消", {"取消", "Cancel", "キャンセル"}},
        {"撤销", {"復原", "Undo", "元に戻す"}},
        {"重做", {"重做", "Redo", "やり直す"}},
        {"剪切", {"剪下", "Cut", "切り取り"}},
        {"复制", {"複製", "Copy", "コピー"}},
        {"粘贴", {"貼上", "Paste", "貼り付け"}},
        {"全选", {"全選", "Select all", "すべて選択"}},
        {"垂直滚动条", {"垂直捲軸", "Vertical scroll bar", "縦スクロールバー"}},
        {"滚动到此处", {"捲動至此", "Scroll here", "ここにスクロール"}},
        {"顶部", {"頂端", "Top", "先頭へ"}},
        {"底部", {"底端", "Bottom", "末尾へ"}},
        {"上一页", {"上一頁", "Page up", "前のページ"}},
        {"下一页", {"下一頁", "Page down", "次のページ"}},
        {"向上滚动", {"向上捲動", "Scroll up", "上にスクロール"}},
        {"向下滚动", {"向下捲動", "Scroll down", "下にスクロール"}},
        {"无法创建存档目录", {"無法建立存檔目錄", "Could not create the data folder", "保存先フォルダーを作成できません"}},
        {"无法锁定存档", {"無法鎖定存檔", "Could not lock the data file", "データファイルをロックできません"}},
        {"无法启动本机服务", {"無法啟動本機服務", "Could not start the local service", "ローカルサービスを開始できません"}},
        {"无法打开小票存档", {"無法開啟小票存檔", "Could not open the receipt file", "メモデータを開けません"}},
        {"无法保存小票", {"無法儲存小票", "Could not save receipts", "メモを保存できません"}},
        {"无法识别这份小票存档。", {"無法辨識這份小票存檔。", "Unrecognized receipt file.", "認識できないメモデータです。"}},
        {"小票编号或正文损坏。", {"小票編號或內容損壞。", "Invalid receipt number or text.", "メモ番号または本文が破損しています。"}},
        {"打印机里的小票正文损坏。", {"印表機中的小票內容損壞。", "Invalid text in the pending receipt.", "印刷中のメモの本文が破損しています。"}},
        {"备忘录内容不能为空", {"備忘錄內容不能為空", "Enter a memo", "メモを入力してください"}},
        {"列表格式", {"列表格式", "List style", "リスト形式"}},
        {"方框", {"方框", "Checkbox", "チェック欄"}},
        {"圆圈", {"圓圈", "Circle", "丸印"}},
        {"圆点", {"圓點", "Bullet", "箇条書き"}},
        {"横线", {"橫線", "Dash", "ダッシュ"}},
        {"星形", {"星形", "Star", "星"}},
        {"菱形", {"菱形", "Diamond", "ひし形"}},
        {"数字列表", {"數字清單", "Numbered list", "番号付き"}},
        {"清除格式", {"清除格式", "Clear formatting", "書式クリア"}},
        {"点击或向右滑动切纸",
         {"點擊或向右滑動切紙", "Click or slide right to cut", "クリックまたは右にスライド"}},
        {"收起主机", {"收起主機", "Collapse", "折りたたむ"}},
        {"展开主机", {"展開主機", "Expand", "開く"}},
        {"隐藏打印机", {"隱藏印表機", "Hide printer", "本体を隠す"}},
        {"显示打印机", {"顯示印表機", "Show printer", "本体を表示"}},
        {"退出", {"結束", "Quit", "終了"}},
        {"收纳夹", {"收納夾", "Archive", "アーカイブ"}},
        {"一键收纳", {"一鍵收納", "Collect all", "すべて収納"}},
        {"一键取出", {"一鍵取出", "Restore all", "すべて戻す"}},
        {"一键删除", {"一鍵刪除", "Delete all", "すべて削除"}},
        {"删除", {"刪除", "Delete", "削除"}},
        {"取出", {"取出", "Restore", "戻す"}},
        {"还没有收纳的小票。", {"還沒有收納的小票。", "No archived receipts.", "収納したメモはありません。"}},
        {"是否永久删除收纳夹里的所有小票？",
         {"是否永久刪除收納夾裡的所有小票？", "Permanently delete all archived receipts?",
          "収納したメモをすべて削除しますか？"}},
        {"是否永久删除这张小票？",
         {"是否永久刪除這張小票？", "Permanently delete this receipt?", "このメモを削除しますか？"}},
        {"一键叠放", {"一鍵疊放", "Stack all", "まとめる"}},
        {"取消叠放", {"取消疊放", "Unstack", "重ね解除"}},
        {"编辑小票", {"編輯小票", "Edit receipt", "メモを編集"}},
        {"小票设置", {"小票設定", "Receipt settings", "メモ設定"}},
        {"收纳便签", {"收納便箋", "Archive receipt", "収納"}},
        {"删除小票", {"刪除小票", "Delete receipt", "メモを削除"}},
        {"批量设置", {"批量設定", "Stack settings", "まとめて設定"}},
        {"批量收纳", {"批量收納", "Archive stack", "まとめて収納"}},
        {"批量删除", {"批量刪除", "Delete stack", "まとめて削除"}},
        {"收回", {"收回", "Return to stack", "戻す"}},
        {"抽出", {"抽出", "Pull out", "取り出す"}},
        {"拖动票堆", {"拖曳票堆", "Move stack", "束を移動"}},
        {"是否永久删除叠放中的小票？",
         {"是否永久刪除疊放中的小票？", "Permanently delete these receipts?", "重ねたメモを削除しますか？"}},
        {"票堆周围没有足够空间。",
         {"票堆周圍沒有足夠空間。", "No room beside this stack.", "周囲に空きがありません。"}},
        {"请先处理打印机里当前的小票。",
         {"請先處理印表機裡目前的小票。", "Finish the current receipt first.",
          "先に本体のメモを処理してください。"}}};
    auto it = texts.constFind(zh);
    return it == texts.constEnd() ? zh : it.value().at(language - 1);
}

QFont face(int px, QFont::Weight weight, const QString &family) {
    static const QStringList families{"Microsoft YaHei UI", "Microsoft JhengHei UI", "Segoe UI", "Yu Gothic UI"};
    QFont font(family.isEmpty() ? families.at(language) : family);
    font.setPixelSize(px);
    font.setWeight(weight);
    return font;
}

QIcon symbol(const QString &name, QColor color) {
    QString key = "rn-" + name + color.name(QColor::HexArgb);
    QPixmap pix;
    if (QPixmapCache::find(key, &pix))
        return QIcon(pix);
    pix = QPixmap(72, 72);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.scale(3, 3);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    auto path = [&](std::initializer_list<QPointF> pts) { p.drawPolyline(QPolygonF(pts)); };
    if (name == "undo" || name == "redo") {
        if (name == "redo") {
            p.translate(24, 0);
            p.scale(-1, 1);
        }
        path({{9, 4}, {3, 10}, {9, 16}});
        QPainterPath arrow(QPointF(4, 10));
        arrow.lineTo(14, 10);
        arrow.cubicTo(20, 10, 21, 14, 21, 19);
        p.drawPath(arrow);
    } else if (name == "copy") {
        p.drawRoundedRect(QRectF(8, 3, 12, 14), 2, 2);
        path({{5, 7}, {4, 7}, {4, 21}, {16, 21}, {16, 20}});
    } else if (name == "paste") {
        path({{8, 5}, {5, 5}, {5, 21}, {19, 21}, {19, 5}, {16, 5}});
        p.drawRoundedRect(QRectF(8, 2, 8, 5), 1.5, 1.5);
        p.drawLine(9, 12, 15, 12);
        p.drawLine(9, 16, 13, 16);
    } else if (name == "select-all") {
        for (int i = 0; i < 4; ++i) {
            path({{3, 8}, {3, 3}, {8, 3}});
            p.translate(24, 0);
            p.rotate(90);
        }
        p.drawRect(QRectF(8, 8, 8, 8));
    } else if (name == "settings") {
        p.translate(12, 12);
        QPolygonF gear;
        for (int i = 0; i < 8; ++i) {
            for (auto [deg, r] : {std::pair{-22.5, 7.5}, {-14., 7.8}, {-9., 10.}, {9., 10.}, {14., 7.8}}) {
                qreal a = qDegreesToRadians(i * 45. + deg);
                gear << QPointF(cos(a) * r, sin(a) * r);
            }
        }
        p.drawPolygon(gear);
        p.drawEllipse(QPointF(0, 0), 3.1, 3.1);
    } else if (name == "list") {
        for (int y : {5, 12, 19}) {
            p.drawLine(8, y, 21, y);
            p.drawEllipse(QPointF(3.5, y), .85, .85);
        }
    } else if (name == "archive-all") {
        path({{3, 13}, {3, 21}, {21, 21}, {21, 13}});
        path({{7, 9}, {12, 14}, {17, 9}});
        p.drawLine(12, 3, 12, 14);
    } else if (name == "collect" || name == "archive") {
        path({{2, 10},
              {5, 4},
              {19, 4},
              {22, 10},
              {22, 20},
              {2, 20},
              {2, 10},
              {8, 10},
              {10, 13},
              {14, 13},
              {16, 10},
              {22, 10}});
    } else if (name == "stack" || name == "unstack") {
        path({{2, 7}, {12, 2}, {22, 7}, {12, 12}, {2, 7}});
        path({{2, 12}, {12, 17}, {22, 12}});
        if (name == "stack")
            path({{2, 17}, {12, 22}, {22, 17}});
        else
            path({{16, 20}, {21, 20}, {21, 15}});
    } else if (name == "play") {
        p.setBrush(color);
        p.drawPolygon(QPolygonF{{6, 4}, {20, 12}, {6, 20}});
    } else if (name == "print") {
        path({{6, 8}, {6, 3}, {18, 3}, {18, 8}});
        path({{6, 17}, {2, 17}, {2, 8}, {22, 8}, {22, 17}, {18, 17}});
        p.drawRect(QRectF(6, 14, 12, 7));
        p.drawPoint(18, 11);
    } else if (name == "cut") {
        p.drawEllipse(QPointF(5.5, 6), 3.1, 3.1);
        p.drawEllipse(QPointF(5.5, 18), 3.1, 3.1);
        p.drawLine(QPointF(8, 8), QPointF(21, 20));
        p.drawLine(QPointF(8, 16), QPointF(21, 4));
    } else if (name == "power") {
        p.drawLine(12, 2, 12, 11);
        p.drawArc(QRectF(3.5, 4, 17, 17), 120 * 16, 300 * 16);
    } else if (name == "minus" || name == "plus") {
        p.drawLine(5, 12, 19, 12);
        if (name == "plus")
            p.drawLine(12, 5, 12, 19);
    } else if (name == "close") {
        p.drawLine(5, 5, 19, 19);
        p.drawLine(19, 5, 5, 19);
    } else if (name == "trash") {
        p.drawLine(3, 6, 21, 6);
        path({{9, 5}, {9, 3}, {15, 3}, {15, 5}});
        path({{5, 6}, {6, 21}, {18, 21}, {19, 6}});
        p.drawLine(10, 10, 10, 17);
        p.drawLine(14, 10, 14, 17);
    } else if (name == "edit") {
        path({{4, 16}, {16, 4}, {20, 8}, {8, 20}, {3, 21}, {4, 16}});
        p.drawLine(13, 7, 17, 11);
    } else if (name == "returnStack") {
        path({{9, 5}, {3, 11}, {9, 17}});
        path({{3, 11}, {15, 11}, {19, 13}, {20, 18}});
    } else if (name == "dock")
        path({{8, 5}, {15, 12}, {8, 19}});
    p.end();
    QPixmapCache::insert(key, pix);
    return QIcon(pix);
}
