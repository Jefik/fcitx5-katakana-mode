#include "katakana.h"

#include <cstdio>
#include <string>

using namespace katakanamode;
using fcitx::Key;
using fcitx::KeyState;
using fcitx::KeyStates;

static int failures = 0, count = 0;

static void check(const char *name, const std::string &got,
                  const std::string &want) {
    count++;
    if (got != want) {
        failures++;
        std::printf("FAIL %s\n  got  %s\n  want %s\n", name, got.c_str(),
                    want.c_str());
    }
}

static void check(const char *name, bool got) {
    check(name, got ? "true" : "false", "true");
}

struct Addon {
    Config config;
    KeepHiragana keep;

    explicit Addon(KanaMode mode = KanaMode::Full) {
        config.mode.setValue(mode);
    }
    bool key(const Key &k) { return keyPress(k, config, keep); }
    bool key(FcitxKeySym sym, KeyStates states = KeyStates()) {
        return key(Key(sym, states));
    }
    std::string commit(const std::string &text) {
        return katakanamode::commit(text, config, keep);
    }
};

int main() {
    const KeyStates ctrl{KeyState::Ctrl};
    const KeyStates ctrlShift{KeyState::Ctrl, KeyState::Shift};

    Addon a;
    check("plain", a.commit("かたかな"), "カタカナ");
    check("small kana kept", a.commit("ちょっと"), "チョット");
    check("small vowels", a.commit("ふぁぃぅぇぉゎゕゖ"), "ファィゥェォヮヵヶ");
    check("mixed with kanji", a.commit("書いてある"), "書イテアル");
    check("wi we", a.commit("ゐゑを"), "ヰヱヲ");
    check("iteration marks", a.commit("こゝろ、たゞ"), "コヽロ、タヾ");
    check("yori digraph", a.commit("ゟ"), "ヨリ");
    check("vu", a.commit("ゔ"), "ヴ");
    check("katakana untouched", a.commit("チョット"), "チョット");
    check("ascii untouched", a.commit("abc"), "abc");
    check("long vowel kept", a.commit("らーめん"), "ラーメン");
    check("combining mark kept", a.commit("か\u309A"), "カ\u309A");

    a.key(FcitxKey_F6);
    check("F6 then Enter", a.commit("ちょっと"), "ちょっと");
    check("only one commit", a.commit("ちょっと"), "チョット");
    a.key(FcitxKey_u, ctrl);
    check("Ctrl+U", a.commit("ひらがな"), "ひらがな");
    a.key(FcitxKey_U, ctrl | KeyState::CapsLock);
    check("Ctrl+U with CapsLock", a.commit("ひ"), "ひ");
    a.key(FcitxKey_F6, KeyState::NumLock);
    check("F6 with NumLock", a.commit("ひ"), "ひ");
    a.key(FcitxKey_F6);
    a.key(FcitxKey_F7);
    check("F7 cancels", a.commit("かな"), "カナ");
    a.key(FcitxKey_F6);
    a.key(FcitxKey_space);
    check("space cancels", a.commit("かな"), "カナ");
    a.key(FcitxKey_F6);
    a.keep.reset();
    check("reset cancels", a.commit("かな"), "カナ");
    a.key(FcitxKey_F6);
    a.key(FcitxKey_Return);
    check("commit during next key", a.commit("かな"), "かな");
    a.key(FcitxKey_F6);
    a.key(FcitxKey_a);
    check("commit on next letter", a.commit("かな"), "かな");
    a.key(FcitxKey_F6);
    a.key(FcitxKey_Control_L);
    a.key(FcitxKey_Left);
    a.key(FcitxKey_Return);
    check("modifiers and Left don't count", a.commit("かな"), "かな");
    a.key(FcitxKey_F6);
    a.key(FcitxKey_F5, ctrlShift);
    a.key(FcitxKey_Return);
    check("Ctrl+Shift+F5 doesn't count", a.commit("かな"), "かな");
    a.key(FcitxKey_F6);
    a.key(FcitxKey_a);
    a.key(FcitxKey_Return);
    check("stale F6 expires", a.commit("あ"), "ア");

    Addon h(KanaMode::Half);
    check("half plain", h.commit("かたかな"), "ｶﾀｶﾅ");
    check("half small", h.commit("ちょっと"), "ﾁｮｯﾄ");
    check("half small vowels", h.commit("ふぁぃぅぇぉゎゕゖ"), "ﾌｧｨｩｪｫﾜｶｹ");
    check("half voiced", h.commit("だんぼーる"), "ﾀﾞﾝﾎﾞｰﾙ");
    check("half semivoiced", h.commit("ぱん"), "ﾊﾟﾝ");
    check("half vu", h.commit("ゔ"), "ｳﾞ");
    check("half no wi/we", h.commit("ゐゑ"), "ヰヱ");
    check("half mixed", h.commit("待ってください"), "待ｯﾃｸﾀﾞｻｲ");
    check("half yori", h.commit("ゟ"), "ﾖﾘ");
    check("half lone ー untouched", h.commit("ー"), "ー");
    check("half kanji ー untouched", h.commit("棒ー"), "棒ー");
    check("half combining after kana", h.commit("か\u3099"), "ｶﾞ");
    check("half spacing mark after kana", h.commit("う゛"), "ｳﾞ");
    h.key(FcitxKey_F6);
    check("half F6", h.commit("ひらがな"), "ひらがな");
    bool afterKana = false;
    convert("ら", KanaMode::Half, afterKana);
    check("half ー across segments",
          convert("ー", KanaMode::Half, afterKana), "ｰ");

    Addon ns(KanaMode::NoSmall);
    check("nosmall", ns.commit("ちょっと待ってください"),
          "チヨツト待ツテクダサイ");
    check("nosmall vowels", ns.commit("ふぁぃぅぇぉゎゕゖ"), "フアイウエオワカケ");
    check("nosmall wi we", ns.commit("ゐゑ"), "ヰヱ");
    check("nosmall katakana untouched", ns.commit("チョット"), "チョット");
    ns.key(FcitxKey_F6);
    check("nosmall F6", ns.commit("ちょっと"), "ちょっと");

    Addon k;
    k.config.hiraganaKeys.setValue(fcitx::KeyList{Key("Control+J"), Key("F6")});
    k.config.cancelKeys.setValue(fcitx::KeyList{Key("Control+K")});
    k.key(FcitxKey_j, ctrl);
    check("custom hiragana key", k.commit("かな"), "かな");
    k.key(FcitxKey_F6);
    k.key(FcitxKey_k, ctrl);
    check("custom cancel key", k.commit("かな"), "カナ");
    k.key(FcitxKey_u, ctrl);
    check("Ctrl+U no longer special", k.commit("かな"), "カナ");

    Addon c;
    check("cycle key handled", c.key(FcitxKey_F6, ctrlShift));
    check("full to half", c.commit("だ"), "ﾀﾞ");
    c.key(FcitxKey_F6, ctrlShift);
    check("half to nosmall", c.commit("ちょっと"), "チヨツト");
    c.key(FcitxKey_F6, ctrlShift);
    check("nosmall to hiragana", c.commit("ちょっと"), "ちょっと");
    check("hiragana stays", c.commit("だ"), "だ");
    c.key(FcitxKey_F6, ctrlShift | KeyState::CapsLock | KeyState::NumLock);
    check("hiragana to full, locks ignored", c.commit("だ"), "ダ");

    c.config.cycleHalf.setValue(false);
    c.config.cycleHiragana.setValue(false);
    c.key(FcitxKey_F6, ctrlShift);
    check("skips half", *c.config.mode == KanaMode::NoSmall);
    c.key(FcitxKey_F6, ctrlShift);
    check("skips hiragana", *c.config.mode == KanaMode::Full);
    c.config.mode.setValue(KanaMode::Half);
    c.key(FcitxKey_F6, ctrlShift);
    check("leaves a skipped mode", *c.config.mode == KanaMode::NoSmall);
    c.config.cycleFull.setValue(false);
    c.config.cycleNoSmall.setValue(false);
    check("none enabled", !c.key(FcitxKey_F6, ctrlShift));
    check("mode unchanged", *c.config.mode == KanaMode::NoSmall);
    c.key(FcitxKey_F6);
    c.key(FcitxKey_F6, ctrlShift);
    check("unhandled cycle key is neutral", c.keep.pending());

    Addon f;
    f.key(FcitxKey_F6);
    f.key(FcitxKey_F6, ctrlShift);
    check("cycling clears F6", f.commit("か"), "ｶ");
    f.config.cycleKey.setValue(fcitx::KeyList{Key("Control+Alt+K")});
    check("old shortcut off", !f.key(FcitxKey_F6, ctrlShift));
    check("custom shortcut", f.key(FcitxKey_k, ctrl | KeyState::Alt));

    fcitx::RawConfig raw;
    raw["Mode"] = "Hiragana";
    Config loaded;
    loaded.load(raw);
    check("loads Mode=Hiragana", *loaded.mode == KanaMode::Hiragana);
    check("default cancel keys", loaded.cancelKeys->size() == 14);
    fcitx::RawConfig saved;
    loaded.save(saved);
    Config reloaded;
    reloaded.load(saved);
    check("save and reload", reloaded == loaded);

    std::printf("%d/%d passed\n", count - failures, count);
    return failures == 0 ? 0 : 1;
}
