// The god system's texts (server; unk_09E528 and the god menus read them).
// Generated from the original's bytes (tools/codegen/data2c.py).
#include "types.h"
#include "game/common.h"
#include "game/SCreature.h"

extern void* const lbl_4_rodata_262C8[1];
extern const char* const lbl_4_rodata_262CC[1];
extern const char* const lbl_4_rodata_262D0[1];
extern const char* const lbl_4_rodata_262D4[1];
extern const char* const lbl_4_rodata_262D8[1];
extern const char* const lbl_4_rodata_262DC[1];
extern const char* const lbl_4_rodata_262E0[1];
extern const char* const lbl_4_rodata_262E4[1];
extern const char* const lbl_4_rodata_262E8[1];
extern const char* const lbl_4_rodata_262EC[1];
extern const char* const lbl_4_rodata_262F0[1];
extern const char* const lbl_4_rodata_262F4[1];
extern const char* const lbl_4_rodata_262F8[1];
extern const char* const lbl_4_rodata_262FC[1];
extern const char* const lbl_4_rodata_26300[1];
extern const char* const lbl_4_rodata_26304[1];
extern const char* const lbl_4_rodata_26308[1];
extern const char* const lbl_4_rodata_2630C[1];
extern const char* const lbl_4_rodata_26310[1];
extern void* const lbl_4_rodata_26314[1];
extern const char* const lbl_4_rodata_26318[1];
extern const char* const lbl_4_rodata_2631C[1];
extern const char* const lbl_4_rodata_26320[1];
extern const char* const lbl_4_rodata_26324[1];
extern const char* const lbl_4_rodata_26328[1];
extern const char* const lbl_4_rodata_2632C[1];
extern const char* const lbl_4_rodata_26330[1];
extern const char* const lbl_4_rodata_26334[1];
extern const char* const lbl_4_rodata_26338[1];
extern const char* const lbl_4_rodata_2633C[1];
extern void* const lbl_4_rodata_26340[1];
extern void* const lbl_4_rodata_26344[1];
extern const char* const lbl_4_rodata_26348[1];
extern const char* const lbl_4_rodata_2634C[1];
extern const char* const lbl_4_rodata_26350[1];
extern const char* const lbl_4_rodata_26354[1];
extern const char* const lbl_4_rodata_26358[1];
extern void* const lbl_4_rodata_2635C[1];
extern void* const lbl_4_rodata_26360[1];
extern const char* const lbl_4_rodata_26364[1];
extern const char* const lbl_4_rodata_26368[1];
extern const char* const lbl_4_rodata_2636C[1];
extern const char* const lbl_4_rodata_26370[1];
extern void* const lbl_4_rodata_26374[1];
extern void* const lbl_4_rodata_26378[1];
extern const char* const lbl_4_rodata_2637C[1];
extern const char* const lbl_4_rodata_26380[1];
extern const char* const lbl_4_rodata_26384[1];
extern const char* const lbl_4_rodata_26388[1];
extern const char* const lbl_4_rodata_2638C[1];
extern const char* const lbl_4_rodata_26390[1];
extern const char* const lbl_4_rodata_26394[1];
extern const char* const lbl_4_rodata_26398[1];
extern const char* const lbl_4_rodata_2639C[1];
extern const char* const lbl_4_rodata_263A0[1];
extern const char* const lbl_4_rodata_263A4[1];
extern const char* const lbl_4_rodata_263A8[1];
extern const char* const lbl_4_rodata_263AC[1];
extern const char* const lbl_4_rodata_263B0[1];
extern const char* const lbl_4_rodata_263B4[1];
extern const char* const lbl_4_rodata_263B8[1];
extern const char* const lbl_4_rodata_263BC[1];
extern const char* const lbl_4_rodata_263C0[1];
extern const char* const lbl_4_rodata_263C4[1];
extern const char* const lbl_4_rodata_263C8[1];
extern const char* const lbl_4_rodata_263CC[1];
extern const char* const lbl_4_rodata_263D0[1];
extern const char* const lbl_4_rodata_263D4[1];
extern u32 lbl_4_data_10140[3];
extern u32 lbl_4_data_1014C[3];
extern u32 lbl_4_data_10470[8];
extern u32 lbl_4_data_1052C[5];
extern u32 lbl_4_data_105C8[22];

extern void* const lbl_4_rodata_262C8[1] = {(void*)&lbl_4_data_1014C};
extern u32 lbl_4_data_10140[3] = {0x83528381, 0x83938367, 0x00000000};
extern u32 lbl_4_data_1014C[3] = {0x82A282DC, 0x82B782AE, 0x00000000};
extern const char* const lbl_4_rodata_262CC[1] = {
    "１０ぷんご",
};
extern const char* const lbl_4_rodata_262D0[1] = {
    "２０ぷんご",
};
extern const char* const lbl_4_rodata_262D4[1] = {
    "３０ぷんご",
};
extern const char* const lbl_4_rodata_262D8[1] = {
    "４０ぷんご",
};
extern const char* const lbl_4_rodata_262DC[1] = {
    "５０ぷんご",
};
extern const char* const lbl_4_rodata_262E0[1] = {
    "６０ぷんご",
};
extern const char* const lbl_4_rodata_262E4[1] = {
    "＜あいことば なし＞",
};
extern const char* const lbl_4_rodata_262E8[1] = {
    "かいしじかんを さいせっていします。",
};
extern const char* const lbl_4_rodata_262EC[1] = {
    "なんびょうか かぞえたあとに きろくしておわります。\nよろしいですか？",
};
extern const char* const lbl_4_rodata_262F0[1] = {
    "このホームランドを とじます。\nよろしいですか？",
};
extern const char* const lbl_4_rodata_262F4[1] = {
    "はこぶねをとじて せかいをかいしします。よろしいですか？",
};
extern const char* const lbl_4_rodata_262F8[1] = {
    "あなたのホームランドの じこしょうかい",
};
extern const char* const lbl_4_rodata_262FC[1] = {
    "じけんぼ",
};
extern const char* const lbl_4_rodata_26300[1] = {
    "かみわざ",
};
extern const char* const lbl_4_rodata_26304[1] = {
    "おりる",
};
extern const char* const lbl_4_rodata_26308[1] = {
    "のぼる",
};
extern const char* const lbl_4_rodata_2630C[1] = {
    "ついせき",
};
extern const char* const lbl_4_rodata_26310[1] = {
    "けいじ",
};
extern void* const lbl_4_rodata_26314[1] = {(void*)&lbl_4_data_10140};
extern const char* const lbl_4_rodata_26318[1] = {
    "だれもいないので おりられません。",
};
extern const char* const lbl_4_rodata_2631C[1] = {
    "うまく ついせきできませんでした。\nいどうちゅうだったようです。",
};
extern const char* const lbl_4_rodata_26320[1] = {
    "うまく ついせきできませんでした。\nおくないに かくれているようです。",
};
extern const char* const lbl_4_rodata_26324[1] = {
    "うまく おりられませんでした。",
};
extern const char* const lbl_4_rodata_26328[1] = {
    "すべてのプレイヤーが ログアウトしました。",
};
extern const char* const lbl_4_rodata_2632C[1] = {
    "%sが ひらきました。",
};
extern const char* const lbl_4_rodata_26330[1] = {
    "じけんぼが まだありません。",
};
extern const char* const lbl_4_rodata_26334[1] = {
    "かみわざに しっぱいしました。",
};
extern const char* const lbl_4_rodata_26338[1] = {
    "ここには まものをおけません。",
};
extern const char* const lbl_4_rodata_2633C[1] = {
    "これいじょう つづらをおけません。",
};
extern void* const lbl_4_rodata_26340[1] = {(void*)&lbl_4_data_10470};
extern void* const lbl_4_rodata_26344[1] = {(void*)&lbl_4_data_10470};
extern u32 lbl_4_data_10470[8] = {0x82B182B1, 0x82C982CD, 0x2082C282, 0xC382E782, 0xF082A882, 0xAF82DC82, 0xB982F181, 0x42000000};
extern const char* const lbl_4_rodata_26348[1] = {
    "まだ だれもいないようです。",
};
extern const char* const lbl_4_rodata_2634C[1] = {
    "パウが たりません。",
};
extern const char* const lbl_4_rodata_26350[1] = {
    "これいじょう かいふくできません。",
};
extern const char* const lbl_4_rodata_26354[1] = {
    "これいじょう ちからをあげられません。",
};
extern const char* const lbl_4_rodata_26358[1] = {
    "ちからをあげられませんでした。",
};
extern void* const lbl_4_rodata_2635C[1] = {(void*)&lbl_4_data_1052C};
extern void* const lbl_4_rodata_26360[1] = {(void*)&lbl_4_data_1052C};
extern u32 lbl_4_data_1052C[5] = {0x82BB82B1, 0x82C982CD, 0x82A282DC, 0x82B982F1, 0x81420000};
extern const char* const lbl_4_rodata_26364[1] = {
    "これいじょう まものをおけません。",
};
extern const char* const lbl_4_rodata_26368[1] = {
    "いまは てをだせないようです。",
};
extern const char* const lbl_4_rodata_2636C[1] = {
    "いまは きろくできません。",
};
extern const char* const lbl_4_rodata_26370[1] = {
    "イベントちゅうは ちゅうだんできません。",
};
extern void* const lbl_4_rodata_26374[1] = {(void*)&lbl_4_data_105C8};
extern void* const lbl_4_rodata_26378[1] = {(void*)&lbl_4_data_105C8};
extern u32 lbl_4_data_105C8[22] = {0x82B682AF, 0x82F182CD, 0x82C182B9, 0x82A282CC, 0x2082B682, 0xE382F182, 0xD182AA20, 0x82C582AB, 0x82DC82B5, 0x82BD8142, 0x0A837081, 0x5B834E82, 0xCC837183, 0x58836083, 0x9382C920, 0x82CD82C8, 0x82B982CE, 0x2082CD82, 0xC182B982, 0xA282B582, 0xDC82B781, 0x42000000};
extern const char* const lbl_4_rodata_2637C[1] = {
    "まものをさそう クエスターを しめしてください。",
};
extern const char* const lbl_4_rodata_26380[1] = {
    "まものをおく ばしょを しめしてください。",
};
extern const char* const lbl_4_rodata_26384[1] = {
    "いかずちをおとす あいてを しめしてください。",
};
extern const char* const lbl_4_rodata_26388[1] = {
    "いきかえらせる あいてを しめしてください。",
};
extern const char* const lbl_4_rodata_2638C[1] = {
    "ちからをあげる あいてを しめしてください。",
};
extern const char* const lbl_4_rodata_26390[1] = {
    "かいふくする あいてを しめしてください。",
};
extern const char* const lbl_4_rodata_26394[1] = {
    "つづらをおくばしょを しめしてください。",
};
extern const char* const lbl_4_rodata_26398[1] = {
    "みみうちする クエスターを しめしてください。",
};
extern const char* const lbl_4_rodata_2639C[1] = {
    "かみさまから こじんてきな みみうちがとどいた。",
};
extern const char* const lbl_4_rodata_263A0[1] = {
    "こじんてきな みみうちを%sにおくった。",
};
extern const char* const lbl_4_rodata_263A4[1] = {
    "こんかいのげんてんが %D％になった。",
};
extern const char* const lbl_4_rodata_263A8[1] = {
    "%s（%sパウ）を おこします。\nよろしいですか？",
};
extern const char* const lbl_4_rodata_263AC[1] = {
    "てん",
};
extern const char* const lbl_4_rodata_263B0[1] = {
    "いまは おいだせません。",
};
extern const char* const lbl_4_rodata_263B4[1] = {
    "%sさんを ゲームに さんかできないように\nログアウトさせて おいだしますか？",
};
extern const char* const lbl_4_rodata_263B8[1] = {
    "%sさんを おいだしました。\n（ＩＤ：%s）\nホームランドを ちゅうだんするまで ゆうこうです。",
};
extern const char* const lbl_4_rodata_263BC[1] = {
    "[チュンソフトからきんきゅうのおしらせ]",
};
extern const char* const lbl_4_rodata_263C0[1] = {
    "わざカーソル",
};
extern const char* const lbl_4_rodata_263C4[1] = {
    "ＢＧＭ",
};
extern const char* const lbl_4_rodata_263C8[1] = {
    "ボリューム",
};
extern const char* const lbl_4_rodata_263CC[1] = {
    "しんどう",
};
extern const char* const lbl_4_rodata_263D0[1] = {
    "てつなぎちょうから メッセージが とどいた。",
};
extern const char* const lbl_4_rodata_263D4[1] = {
    "てつなぎちょうで メッセージをとどけた。 ",
};
