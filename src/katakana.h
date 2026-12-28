// Settings, hiragana to katakana conversion and key handling, independent of
// the running fcitx5 instance.
//
//   ちょっと  ->  チョット (Full), ﾁｮｯﾄ (Half), チヨツト (NoSmall)
#ifndef KATAKANAMODE_KATAKANA_H
#define KATAKANAMODE_KATAKANA_H

#include <fcitx-config/configuration.h>
#include <fcitx-config/enum.h>
#include <fcitx-utils/i18n.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/utf8.h>

#include <string>
#include <string_view>

namespace katakanamode {

// In cycling order.
enum class KanaMode { Hiragana, Full, Half, NoSmall };

FCITX_CONFIG_ENUM_NAME(KanaMode, "Hiragana", "Full", "Half", "NoSmall");
// Labels of the stored values in fcitx5-configtool.
struct KanaModeAnnotation : fcitx::EnumAnnotation {
    void dumpDescription(fcitx::RawConfig &config) const {
        constexpr const char *labels[] = {"Hiragana", "Fullwidth katakana",
                                          "Halfwidth katakana",
                                          "Fullwidth without small kana"};
        for (int i = 0; i < 4; i++) {
            config.setValueByPath("EnumI18n/" + std::to_string(i),
                                  _(labels[i]));
        }
    }
};

FCITX_CONFIGURATION(
    Config,
    fcitx::OptionWithAnnotation<KanaMode, KanaModeAnnotation> mode{
        this, "Mode", _("Mode"), KanaMode::Full};
    fcitx::KeyListOption cycleKey{
        this,
        "CycleKey",
        _("Cycle mode"),
        {fcitx::Key("Control+Shift+F6")},
        fcitx::KeyListConstrain(fcitx::KeyConstrainFlag::AllowModifierLess)};
    fcitx::Option<bool> cycleHiragana{this, "CycleHiragana",
                                      _("Cycle through Hiragana"), true};
    fcitx::Option<bool> cycleFull{this, "CycleFull",
                                  _("Cycle through Fullwidth katakana"), true};
    fcitx::Option<bool> cycleHalf{this, "CycleHalf",
                                  _("Cycle through Halfwidth katakana"), true};
    fcitx::Option<bool> cycleNoSmall{
        this, "CycleNoSmall", _("Cycle through Fullwidth without small kana"),
        true};
    fcitx::KeyListOption hiraganaKeys{
        this,
        "HiraganaKeys",
        _("Keep the next commit in hiragana"),
        {fcitx::Key("F6"), fcitx::Key("Control+U")},
        fcitx::KeyListConstrain(fcitx::KeyConstrainFlag::AllowModifierLess)};
    // Keys that leave Mozc's hiragana candidate, so the next commit is
    // converted again.
    fcitx::KeyListOption cancelKeys{
        this,
        "CancelKeys",
        _("Cancel keeping hiragana"),
        {fcitx::Key("F7"), fcitx::Key("F8"), fcitx::Key("F9"),
         fcitx::Key("F10"), fcitx::Key("Control+I"), fcitx::Key("Control+O"),
         fcitx::Key("Control+P"), fcitx::Key("Control+T"), fcitx::Key("space"),
         fcitx::Key("Henkan"), fcitx::Key("Up"), fcitx::Key("Down"),
         fcitx::Key("Escape"), fcitx::Key("BackSpace")},
        fcitx::KeyListConstrain(fcitx::KeyConstrainFlag::AllowModifierLess)};);

inline const char *modeName(KanaMode mode) {
    constexpr const char *names[] = {"ひらがな", "カタカナ (全角)",
                                     "ｶﾀｶﾅ (半角)", "カタカナ (小書きなし)"};
    return names[static_cast<int>(mode)];
}

// Appends the halfwidth form of a fullwidth katakana. JIS X 0201 has no ヰ ヱ
// ヽ ヾ (left fullwidth) and no small ヮ ヵ ヶ (made full size).
inline void appendHalfwidth(std::u32string &out, char32_t kata) {
    constexpr std::u32string_view full =
        U"アイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホ"
        U"マミムメモヤユヨラリルレロワヲンァィゥェォャュョッヮヵヶ";
    constexpr std::u32string_view half =
        U"ｱｲｳｴｵｶｷｸｹｺｻｼｽｾｿﾀﾁﾂﾃﾄﾅﾆﾇﾈﾉﾊﾋﾌﾍﾎ"
        U"ﾏﾐﾑﾒﾓﾔﾕﾖﾗﾘﾙﾚﾛﾜｦﾝｧｨｩｪｫｬｭｮｯﾜｶｹ";
    static_assert(full.size() == half.size());
    constexpr std::u32string_view voiced =
        U"カキクケコサシスセソタチツテトハヒフヘホ";
    constexpr std::u32string_view semivoiced = U"ハヒフヘホ";

    char32_t mark = 0;
    if (kata == U'ヴ') {
        kata = U'ウ';
        mark = U'ﾞ';
    } else if (voiced.find(kata - 1) != voiced.npos) {
        kata -= 1; // ガ = カ + 1
        mark = U'ﾞ';
    } else if (semivoiced.find(kata - 2) != semivoiced.npos) {
        kata -= 2; // パ = ハ + 2
        mark = U'ﾟ';
    }
    const auto i = full.find(kata);
    out += i == full.npos ? kata : half[i];
    if (mark) {
        out += mark;
    }
}

// afterKana carries over between the segments of a text: in Half mode, marks
// and ー following a converted kana are converted too.
inline std::string convert(std::string_view text, KanaMode mode,
                           bool &afterKana) {
    constexpr std::u32string_view small = U"ぁぃぅぇぉっゃゅょゎゕゖ";
    constexpr std::u32string_view enlarged = U"アイウエオツヤユヨワカケ";
    static_assert(small.size() == enlarged.size());

    if (mode == KanaMode::Hiragana || !fcitx::utf8::validate(text)) {
        return std::string(text);
    }
    const bool half = mode == KanaMode::Half;
    std::u32string out;
    for (char32_t c : fcitx::utf8::MakeUTF8CharRange(text)) {
        std::u32string kata;
        const auto i = small.find(c);
        if (mode == KanaMode::NoSmall && i != small.npos) {
            kata = enlarged[i];
        } else if ((c >= U'ぁ' && c <= U'ゖ') || c == U'ゝ' || c == U'ゞ') {
            kata = c + 0x60;
        } else if (c == U'ゟ') {
            kata = U"ヨリ"; // no katakana counterpart
        }

        if (!kata.empty()) {
            for (char32_t k : kata) {
                if (half) {
                    appendHalfwidth(out, k);
                } else {
                    out += k;
                }
            }
            afterKana = true;
        } else if (half && afterKana && (c == 0x3099 || c == U'゛')) {
            out += U'ﾞ';
        } else if (half && afterKana && (c == 0x309A || c == U'゜')) {
            out += U'ﾟ';
        } else if (half && afterKana && c == U'ー') {
            out += U'ｰ';
        } else {
            out += c;
            afterKana = false;
        }
    }
    std::string result;
    for (char32_t c : out) {
        result += fcitx::utf8::UCS4ToUTF8(c);
    }
    return result;
}

inline std::string convert(std::string_view text, KanaMode mode) {
    bool afterKana = false;
    return convert(text, mode, afterKana);
}

// Key::check() plus ignoring letter case.
inline bool matches(const fcitx::Key &key, const fcitx::KeyList &list) {
    auto fold = [](const fcitx::Key &k) {
        auto sym = static_cast<uint32_t>(k.sym());
        if (sym >= 'A' && sym <= 'Z') {
            sym += 'a' - 'A';
        }
        return fcitx::Key(static_cast<fcitx::KeySym>(sym), k.states(),
                          k.code());
    };
    const auto folded = fold(key);
    for (const auto &other : list) {
        if (folded.check(fold(other))) {
            return true;
        }
    }
    return false;
}

// Modifiers on their own, moving between segments and Ctrl+Shift+F1-F12
// (other addons' shortcuts) neither commit nor change the candidate.
inline bool isNeutral(const fcitx::Key &key) {
    const auto sym = static_cast<uint32_t>(key.sym());
    return (sym >= FcitxKey_Shift_L && sym <= FcitxKey_Hyper_R) ||
           sym == FcitxKey_ISO_Level3_Shift || sym == FcitxKey_Left ||
           sym == FcitxKey_Right ||
           (key.states().test(fcitx::KeyState::Ctrl) &&
            key.states().test(fcitx::KeyState::Shift) && sym >= FcitxKey_F1 &&
            sym <= FcitxKey_F12);
}

// Set by a hiragana key: the next commit is left alone. Mozc commits that
// candidate while handling the next key (Enter, or the next word's first
// letter), so one more key may pass (graceUsed_); after that it's dropped.
class KeepHiragana {
public:
    void press(const fcitx::Key &key, const Config &config) {
        if (matches(key, *config.hiraganaKeys)) {
            pending_ = true;
            graceUsed_ = false;
        } else if (matches(key, *config.cancelKeys)) {
            pending_ = false;
        } else if (pending_ && !isNeutral(key)) {
            pending_ = !graceUsed_;
            graceUsed_ = true;
        }
    }

    void reset() { pending_ = false; }
    bool pending() const { return pending_; }

private:
    bool pending_ = false;
    bool graceUsed_ = false;
};

// Moves to the next mode the cycle visits; false if it visits none.
inline bool cycleMode(Config &config) {
    const bool enabled[] = {*config.cycleHiragana, *config.cycleFull,
                            *config.cycleHalf, *config.cycleNoSmall};
    const int current = static_cast<int>(*config.mode);
    for (int step = 1; step <= 4; step++) {
        const int next = (current + step) % 4;
        if (enabled[next]) {
            config.mode.setValue(static_cast<KanaMode>(next));
            return true;
        }
    }
    return false;
}

// Handles a key press. Returns true if it changed the mode, in which case the
// key is ours and the mode has to be saved.
inline bool keyPress(const fcitx::Key &key, Config &config,
                     KeepHiragana &keep) {
    if (matches(key, *config.cycleKey) && cycleMode(config)) {
        keep.reset();
        return true;
    }
    keep.press(key, config);
    return false;
}

inline std::string commit(const std::string &text, const Config &config,
                          KeepHiragana &keep) {
    if (keep.pending()) {
        keep.reset();
        return text;
    }
    return convert(text, *config.mode);
}

} // namespace katakanamode

#endif
