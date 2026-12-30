#include "SequencerEngine.h"
#include <algorithm>
#include <cmath>

namespace nocturn
{

SequencerEngine::SequencerEngine()
    : tracks_(createInitialTracks())
{
    const auto& p = getPatternPresets()[0];
    patternPresetId_ = p.id;
    bpm_.store(p.bpm);
    swing_.store(p.swing);
}

std::array<SampleTrack, 8> SequencerEngine::getTracksSnapshot() const
{
    const juce::ScopedLock sl(lock_);
    return tracks_;
}

SampleTrack SequencerEngine::getTrackSnapshot(int index) const
{
    const juce::ScopedLock sl(lock_);
    return tracks_[static_cast<size_t>(juce::jlimit(0, 7, index))];
}

LedChaseSettings SequencerEngine::getChaseSettings() const
{
    const juce::ScopedLock sl(lock_);
    return chaseSettings_;
}

juce::String SequencerEngine::getPatternPresetId() const
{
    const juce::ScopedLock sl(lock_);
    return patternPresetId_;
}

void SequencerEngine::setPlaying(bool play)
{
    isPlaying_.store(play);
    if (!play)
        currentStep_.store(-1);
}

void SequencerEngine::togglePlay()
{
    setPlaying(!isPlaying_.load());
}

void SequencerEngine::setBpm(int bpm)
{
    bpm_.store(juce::jlimit(60, 200, bpm));
}

void SequencerEngine::setSwing(int swing)
{
    swing_.store(juce::jlimit(0, 65, swing));
}

void SequencerEngine::setXfaderTarget(CrossfaderTarget target)
{
    xfaderTarget_.store(target);
}

void SequencerEngine::setXfaderValue(int val)
{
    xfaderValue_.store(protocol::clampMidi8(val));
}

void SequencerEngine::setSelectedSample(int index)
{
    const int clamped = juce::jlimit(0, 7, index);
    selectedSample_.store(clamped);
    const auto t = getTrackSnapshot(clamped);
    const int maxPage = std::max(0, t.lengthInt() / 16 - 1);
    if (activePage_.load() > maxPage)
        activePage_.store(maxPage);
}

void SequencerEngine::setSelectedAttrIndex(int index)
{
    const int clamped = juce::jlimit(0, kNumKnobAttributes - 1, index);
    selectedAttrIndex_.store(clamped);
    activeBank_.store(getKnobAttributes()[static_cast<size_t>(clamped)].bank);
}

void SequencerEngine::setActiveBank(KnobBank bank)
{
    activeBank_.store(bank);
    const auto indices = getAttributeIndicesForBank(bank);
    const int cur = selectedAttrIndex_.load();
    if (!indices.empty() && std::find(indices.begin(), indices.end(), cur) == indices.end())
        selectedAttrIndex_.store(indices.front());
}

void SequencerEngine::toggleBank()
{
    setActiveBank(activeBank_.load() == KnobBank::Bank1 ? KnobBank::Bank2 : KnobBank::Bank1);
}

void SequencerEngine::setActivePage(int page)
{
    const auto t = getTrackSnapshot(selectedSample_.load());
    const int maxPage = std::max(0, t.lengthInt() / 16 - 1);
    activePage_.store(juce::jlimit(0, maxPage, page));
}

void SequencerEngine::setFollowPlayhead(bool follow)
{
    followPlayhead_.store(follow);
}

void SequencerEngine::toggleFollowPlayhead()
{
    followPlayhead_.store(!followPlayhead_.load());
}

void SequencerEngine::setShiftActive(bool active)
{
    shiftActive_.store(active);
}

void SequencerEngine::toggleShift()
{
    shiftActive_.store(!shiftActive_.load());
}

void SequencerEngine::setChaseSettings(const LedChaseSettings& s)
{
    const juce::ScopedLock sl(lock_);
    chaseSettings_ = s;
    chaseSettings_.gatePercent = juce::jlimit(15, 95, chaseSettings_.gatePercent);
    chaseSettings_.midiOutChannel = protocol::clampChannel(chaseSettings_.midiOutChannel);
    chaseSettings_.midiNoteGlobalChannel = protocol::clampChannel(chaseSettings_.midiNoteGlobalChannel);
    chaseSettings_.ledOnValue = (chaseSettings_.ledOnValue == 1) ? 1 : 127;
    chaseSettings_.paceMs = juce::jlimit(0, 8, chaseSettings_.paceMs);
}

void SequencerEngine::toggleStep(int trackIndex, int globalStepIdx)
{
    if (trackIndex < 0 || trackIndex >= 8 || globalStepIdx < 0 || globalStepIdx >= 64) return;
    const juce::ScopedLock sl(lock_);
    auto& t = tracks_[static_cast<size_t>(trackIndex)];
    if (globalStepIdx >= t.lengthInt()) return;
    t.steps[static_cast<size_t>(globalStepIdx)] = !t.steps[static_cast<size_t>(globalStepIdx)];
}

void SequencerEngine::setStep(int trackIndex, int globalStepIdx, bool on)
{
    if (trackIndex < 0 || trackIndex >= 8 || globalStepIdx < 0 || globalStepIdx >= 64) return;
    const juce::ScopedLock sl(lock_);
    auto& t = tracks_[static_cast<size_t>(trackIndex)];
    if (globalStepIdx >= t.lengthInt()) return;
    t.steps[static_cast<size_t>(globalStepIdx)] = on;
}

void SequencerEngine::setStepVelocity(int trackIndex, int globalStepIdx, int vel)
{
    if (trackIndex < 0 || trackIndex >= 8 || globalStepIdx < 0 || globalStepIdx >= 64) return;
    const juce::ScopedLock sl(lock_);
    tracks_[static_cast<size_t>(trackIndex)].velocities[static_cast<size_t>(globalStepIdx)] =
        juce::jlimit(protocol::kMinVelocity, protocol::kMaxVelocity, vel);
}

void SequencerEngine::setKnobParam(int trackIndex, KnobAttribute attr, int value)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::ScopedLock sl(lock_);
    tracks_[static_cast<size_t>(trackIndex)].params.set(attr, value);
}

void SequencerEngine::setKnobParamFloat(int trackIndex, KnobAttribute attr, float value)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::ScopedLock sl(lock_);
    tracks_[static_cast<size_t>(trackIndex)].params.setFloat(attr, value);
}

void SequencerEngine::setTrackMidiNote(int trackIndex, int midiNote)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::ScopedLock sl(lock_);
    tracks_[static_cast<size_t>(trackIndex)].midiNote = protocol::clampMidi7(midiNote);
}

void SequencerEngine::setTrackOutputRoute(int trackIndex, OutputRoute route)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::ScopedLock sl(lock_);
    tracks_[static_cast<size_t>(trackIndex)].outputRoute = route;
}

void SequencerEngine::toggleMute(int trackIndex)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::ScopedLock sl(lock_);
    auto& t = tracks_[static_cast<size_t>(trackIndex)];
    t.muted = !t.muted;
}

void SequencerEngine::setMuted(int trackIndex, bool muted)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::ScopedLock sl(lock_);
    tracks_[static_cast<size_t>(trackIndex)].muted = muted;
}

void SequencerEngine::clearTrack(int trackIndex)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::ScopedLock sl(lock_);
    tracks_[static_cast<size_t>(trackIndex)].steps.fill(false);
}

void SequencerEngine::applyLengthExpansion(SampleTrack& t, StepLength nextLength)
{
    const int oldLen = t.lengthInt();
    const int newLen = static_cast<int>(nextLength);
    if (newLen > oldLen)
    {
        bool upperHasNotes = false;
        for (int i = oldLen; i < newLen; ++i)
        {
            if (t.steps[static_cast<size_t>(i)]) { upperHasNotes = true; break; }
        }
        if (!upperHasNotes)
        {
            for (int i = oldLen; i < newLen; ++i)
            {
                t.steps[static_cast<size_t>(i)] = t.steps[static_cast<size_t>(i % oldLen)];
                t.velocities[static_cast<size_t>(i)] = t.velocities[static_cast<size_t>(i % oldLen)];
            }
        }
    }
    t.stepLength = nextLength;
}

void SequencerEngine::setTrackLength(int trackIndex, StepLength len)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    {
        const juce::ScopedLock sl(lock_);
        applyLengthExpansion(tracks_[static_cast<size_t>(trackIndex)], len);
    }
    if (trackIndex == selectedSample_.load())
    {
        const int maxPage = static_cast<int>(len) / 16 - 1;
        if (activePage_.load() > maxPage)
            activePage_.store(maxPage);
    }
}

void SequencerEngine::setAllTracksLength(StepLength len)
{
    {
        const juce::ScopedLock sl(lock_);
        for (auto& t : tracks_)
            applyLengthExpansion(t, len);
    }
    const int maxPage = static_cast<int>(len) / 16 - 1;
    if (activePage_.load() > maxPage)
        activePage_.store(maxPage);
}

void SequencerEngine::copyPageToNext(int trackIndex, int fromPage)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    int toPage = fromPage;
    {
        const juce::ScopedLock sl(lock_);
        auto& t = tracks_[static_cast<size_t>(trackIndex)];
        const int pageCount = t.lengthInt() / 16;
        if (pageCount <= 1) return;
        toPage = (fromPage + 1) % pageCount;
        const int srcStart = fromPage * 16;
        const int dstStart = toPage * 16;
        for (int i = 0; i < 16; ++i)
        {
            t.steps[static_cast<size_t>(dstStart + i)] = t.steps[static_cast<size_t>(srcStart + i)];
            t.velocities[static_cast<size_t>(dstStart + i)] = t.velocities[static_cast<size_t>(srcStart + i)];
        }
    }
    activePage_.store(toPage);
}

void SequencerEngine::setTrackCustomSample(int trackIndex, const juce::String& name, const juce::String& path)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::ScopedLock sl(lock_);
    tracks_[static_cast<size_t>(trackIndex)].customSampleName = name;
    tracks_[static_cast<size_t>(trackIndex)].customSamplePath = path;
}

void SequencerEngine::clearTrackCustomSample(int trackIndex)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::ScopedLock sl(lock_);
    tracks_[static_cast<size_t>(trackIndex)].customSampleName.clear();
    tracks_[static_cast<size_t>(trackIndex)].customSamplePath.clear();
}

void SequencerEngine::loadPatternPreset(const juce::String& presetId)
{
    const auto& presets = getPatternPresets();
    const PatternPreset* found = nullptr;
    for (const auto& p : presets)
    {
        if (presetId == p.id) { found = &p; break; }
    }
    if (!found) return;

    bpm_.store(found->bpm);
    swing_.store(found->swing);

    const juce::ScopedLock sl(lock_);
    patternPresetId_ = found->id;
    for (size_t idx = 0; idx < 8; ++idx)
    {
        auto& t = tracks_[idx];
        t.steps = expandTo64Steps(found->patterns[idx].data(), 16, true);
        std::array<int, 16> vels {};
        for (size_t s = 0; s < 16; ++s)
            vels[s] = (found->patterns[idx][s] && (s % 4 == 0)) ? 114 : protocol::kDefaultVelocity;
        t.velocities = expandTo64Velocities(vels.data(), 16, t.steps);
    }
}

std::vector<SavedPattern> SequencerEngine::getSavedPatterns() const
{
    const juce::ScopedLock sl(lock_);
    return savedPatterns_;
}

void SequencerEngine::saveCurrentPattern(const juce::String& name, const juce::String& projectTitle)
{
    const juce::ScopedLock sl(lock_);
    SavedPattern entry;
    entry.id = "pat-" + juce::String(juce::Time::currentTimeMillis());
    entry.name = name.trim().isNotEmpty()
        ? name.trim()
        : ("Pattern " + juce::String(savedPatterns_.size() + 1) + " (" + juce::String(static_cast<int>(std::round(effectiveBpm_.load()))) + " BPM)");
    entry.projectTitle = projectTitle.trim();
    entry.savedAt = juce::Time::getCurrentTime().toISO8601(true);
    entry.bpm = static_cast<int>(std::round(effectiveBpm_.load()));
    entry.swing = swing_.load();
    for (size_t i = 0; i < 8; ++i)
    {
        entry.tracks[i].index = tracks_[i].index;
        entry.tracks[i].muted = tracks_[i].muted;
        entry.tracks[i].stepLength = tracks_[i].stepLength;
        entry.tracks[i].steps = tracks_[i].steps;
        entry.tracks[i].velocities = tracks_[i].velocities;
        entry.tracks[i].params = tracks_[i].params;
        entry.tracks[i].midiNote = tracks_[i].midiNote;
        entry.tracks[i].outputRoute = tracks_[i].outputRoute;
    }
    savedPatterns_.insert(savedPatterns_.begin(), std::move(entry));
}

bool SequencerEngine::loadSavedPattern(const juce::String& id)
{
    const juce::ScopedLock sl(lock_);
    for (const auto& pat : savedPatterns_)
    {
        if (pat.id != id) continue;
        bpm_.store(pat.bpm);
        swing_.store(pat.swing);
        for (size_t i = 0; i < 8; ++i)
        {
            const auto& st = pat.tracks[i];
            auto& t = tracks_[i];
            t.muted = st.muted;
            t.stepLength = st.stepLength;
            t.steps = st.steps;
            t.velocities = st.velocities;
            t.params = st.params;
            t.midiNote = protocol::clampMidi7(st.midiNote);
            t.outputRoute = st.outputRoute;
        }
        const int maxPage = tracks_[static_cast<size_t>(selectedSample_.load())].lengthInt() / 16 - 1;
        if (activePage_.load() > maxPage)
            activePage_.store(maxPage);
        return true;
    }
    return false;
}

void SequencerEngine::deleteSavedPattern(const juce::String& id)
{
    const juce::ScopedLock sl(lock_);
    savedPatterns_.erase(std::remove_if(savedPatterns_.begin(), savedPatterns_.end(),
                                        [&](const SavedPattern& p) { return p.id == id; }),
                         savedPatterns_.end());
}

static juce::var patternToVar(const SavedPattern& pat)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("id", pat.id);
    obj->setProperty("name", pat.name);
    obj->setProperty("projectTitle", pat.projectTitle);
    obj->setProperty("savedAt", pat.savedAt);
    obj->setProperty("bpm", pat.bpm);
    obj->setProperty("swing", pat.swing);

    juce::Array<juce::var> tracksArr;
    const auto& attrs = getKnobAttributes();
    for (size_t i = 0; i < 8; ++i)
    {
        const auto& ts = pat.tracks[i];
        auto* tobj = new juce::DynamicObject();
        tobj->setProperty("index", ts.index);
        tobj->setProperty("muted", ts.muted);
        tobj->setProperty("stepLength", static_cast<int>(ts.stepLength));
        tobj->setProperty("midiNote", ts.midiNote);
        tobj->setProperty("outputRoute", static_cast<int>(ts.outputRoute));

        juce::Array<juce::var> stepsArr, velsArr;
        for (size_t s = 0; s < 64; ++s)
        {
            stepsArr.add(ts.steps[s]);
            velsArr.add(ts.velocities[s]);
        }
        tobj->setProperty("steps", stepsArr);
        tobj->setProperty("velocities", velsArr);

        auto* pobj = new juce::DynamicObject();
        for (size_t a = 0; a < static_cast<size_t>(kNumKnobAttributes); ++a)
            pobj->setProperty(attrs[a].id, static_cast<double>(ts.params.values[a]));
        tobj->setProperty("params", juce::var(pobj));
        tracksArr.add(juce::var(tobj));
    }
    obj->setProperty("tracks", tracksArr);
    return juce::var(obj);
}

static bool varToPattern(const juce::var& v, SavedPattern& out)
{
    auto* obj = v.getDynamicObject();
    if (!obj) return false;
    const auto name = obj->getProperty("name").toString();
    const auto* tracksArr = obj->getProperty("tracks").getArray();
    if (name.isEmpty() || !tracksArr) return false;

    out.id = obj->hasProperty("id") ? obj->getProperty("id").toString() : ("pat-" + juce::String(juce::Time::currentTimeMillis()));
    out.name = name;
    out.projectTitle = obj->hasProperty("projectTitle") ? obj->getProperty("projectTitle").toString() : juce::String{};
    out.savedAt = obj->getProperty("savedAt").toString();
    out.bpm = juce::jlimit(60, 200, static_cast<int>(obj->getProperty("bpm")));
    out.swing = juce::jlimit(0, 65, static_cast<int>(obj->getProperty("swing")));

    const auto& attrs = getKnobAttributes();
    for (int i = 0; i < 8; ++i)
    {
        auto& ts = out.tracks[static_cast<size_t>(i)];
        ts.index = i;
        ts.stepLength = StepLength::Steps16;
        ts.velocities.fill(protocol::kDefaultVelocity);
        ts.params = SampleParams{}; // ensures pitch=64, pan=64, res=24, drv=0, str=0 on older saved patterns
        ts.midiNote = 36 + i;
        ts.outputRoute = OutputRoute::Main;
    }

    for (const auto& tv : *tracksArr)
    {
        auto* tobj = tv.getDynamicObject();
        if (!tobj) continue;
        const int idx = juce::jlimit(0, 7, static_cast<int>(tobj->getProperty("index")));
        auto& ts = out.tracks[static_cast<size_t>(idx)];
        ts.index = idx;
        ts.muted = static_cast<bool>(tobj->getProperty("muted"));
        ts.stepLength = normalizeStepLength(static_cast<int>(tobj->getProperty("stepLength")));
        if (tobj->hasProperty("midiNote"))
            ts.midiNote = protocol::clampMidi7(static_cast<int>(tobj->getProperty("midiNote")));
        if (tobj->hasProperty("outputRoute"))
            ts.outputRoute = static_cast<OutputRoute>(juce::jlimit(0, 2, static_cast<int>(tobj->getProperty("outputRoute"))));

        if (const auto* sArr = tobj->getProperty("steps").getArray())
        {
            std::vector<bool> raw;
            raw.reserve(static_cast<size_t>(sArr->size()));
            for (const auto& sv : *sArr) raw.push_back(static_cast<bool>(sv));
            bool tmp[64] {};
            const size_t n = std::min<size_t>(64, raw.size());
            for (size_t k = 0; k < n; ++k) tmp[k] = raw[k];
            ts.steps = expandTo64Steps(tmp, n, true);
        }

        if (const auto* vArr = tobj->getProperty("velocities").getArray())
        {
            int tmp[64] {};
            const size_t n = std::min<size_t>(64, static_cast<size_t>(vArr->size()));
            for (size_t k = 0; k < n; ++k) tmp[k] = static_cast<int>((*vArr)[static_cast<int>(k)]);
            ts.velocities = expandTo64Velocities(tmp, n, ts.steps);
        }

        if (auto* pobj = tobj->getProperty("params").getDynamicObject())
        {
            for (size_t a = 0; a < static_cast<size_t>(kNumKnobAttributes); ++a)
            {
                if (pobj->hasProperty(attrs[a].id))
                    ts.params.values[a] = juce::jlimit(0.0f, 127.0f, static_cast<float>(static_cast<double>(pobj->getProperty(attrs[a].id))));
            }
        }
    }
    return true;
}

int SequencerEngine::importPatternsFromJson(const juce::String& jsonText)
{
    const auto parsed = juce::JSON::parse(jsonText);
    const auto* arr = parsed.getArray();
    if (!arr) return 0;

    int imported = 0;
    const juce::ScopedLock sl(lock_);
    for (const auto& item : *arr)
    {
        SavedPattern pat;
        if (varToPattern(item, pat))
        {
            savedPatterns_.insert(savedPatterns_.begin() + imported, std::move(pat));
            ++imported;
        }
    }
    return imported;
}

juce::String SequencerEngine::exportPatternsToJson() const
{
    const juce::ScopedLock sl(lock_);
    juce::Array<juce::var> arr;
    for (const auto& p : savedPatterns_)
        arr.add(patternToVar(p));
    return juce::JSON::toString(juce::var(arr), false);
}

juce::var SequencerEngine::toStateVar() const
{
    const juce::ScopedLock sl(lock_);
    auto* root = new juce::DynamicObject();
    root->setProperty("bpm", bpm_.load());
    root->setProperty("swing", swing_.load());
    root->setProperty("selectedSample", selectedSample_.load());
    root->setProperty("selectedAttrIndex", selectedAttrIndex_.load());
    root->setProperty("activeBank", static_cast<int>(activeBank_.load()));
    root->setProperty("activePage", activePage_.load());
    root->setProperty("followPlayhead", followPlayhead_.load());
    root->setProperty("xfaderValue", xfaderValue_.load());
    root->setProperty("xfaderTarget", static_cast<int>(xfaderTarget_.load()));
    root->setProperty("patternPresetId", patternPresetId_);

    auto* chase = new juce::DynamicObject();
    chase->setProperty("mode", static_cast<int>(chaseSettings_.mode));
    chase->setProperty("gatePercent", chaseSettings_.gatePercent);
    chase->setProperty("autoSelectOnKnobTurn", chaseSettings_.autoSelectOnKnobTurn);
    chase->setProperty("syncOnEveryEvent", chaseSettings_.syncOnEveryEvent);
    chase->setProperty("midiOutChannel", chaseSettings_.midiOutChannel);
    chase->setProperty("autoDetectChannel", chaseSettings_.autoDetectChannel);
    chase->setProperty("ledOnValue", chaseSettings_.ledOnValue);
    chase->setProperty("paceMs", chaseSettings_.paceMs);
    chase->setProperty("beatRingPulse", chaseSettings_.beatRingPulse);
    chase->setProperty("encoderMode", static_cast<int>(chaseSettings_.encoderMode));
    chase->setProperty("transportBackend", static_cast<int>(chaseSettings_.transportBackend));
    chase->setProperty("midiNoteOutEnabled", chaseSettings_.midiNoteOutEnabled);
    chase->setProperty("midiNotePerLaneChannels", chaseSettings_.midiNotePerLaneChannels);
    chase->setProperty("midiNoteGlobalChannel", chaseSettings_.midiNoteGlobalChannel);
    root->setProperty("chaseSettings", juce::var(chase));

    SavedPattern current;
    current.id = "active";
    current.name = "active";
    current.bpm = bpm_.load();
    current.swing = swing_.load();
    for (size_t i = 0; i < 8; ++i)
    {
        current.tracks[i].index = tracks_[i].index;
        current.tracks[i].muted = tracks_[i].muted;
        current.tracks[i].stepLength = tracks_[i].stepLength;
        current.tracks[i].steps = tracks_[i].steps;
        current.tracks[i].velocities = tracks_[i].velocities;
        current.tracks[i].params = tracks_[i].params;
        current.tracks[i].midiNote = tracks_[i].midiNote;
        current.tracks[i].outputRoute = tracks_[i].outputRoute;
    }
    root->setProperty("activePattern", patternToVar(current));

    juce::Array<juce::var> bank;
    for (const auto& p : savedPatterns_) bank.add(patternToVar(p));
    root->setProperty("savedPatterns", bank);

    return juce::var(root);
}

void SequencerEngine::fromStateVar(const juce::var& v)
{
    auto* root = v.getDynamicObject();
    if (!root) return;

    const juce::ScopedLock sl(lock_);
    if (root->hasProperty("bpm")) bpm_.store(juce::jlimit(60, 200, static_cast<int>(root->getProperty("bpm"))));
    if (root->hasProperty("swing")) swing_.store(juce::jlimit(0, 65, static_cast<int>(root->getProperty("swing"))));
    if (root->hasProperty("selectedSample")) selectedSample_.store(juce::jlimit(0, 7, static_cast<int>(root->getProperty("selectedSample"))));
    if (root->hasProperty("selectedAttrIndex"))
    {
        const int idx = juce::jlimit(0, kNumKnobAttributes - 1, static_cast<int>(root->getProperty("selectedAttrIndex")));
        selectedAttrIndex_.store(idx);
        activeBank_.store(getKnobAttributes()[static_cast<size_t>(idx)].bank);
    }
    if (root->hasProperty("activeBank"))
        activeBank_.store(static_cast<int>(root->getProperty("activeBank")) == 2 ? KnobBank::Bank2 : KnobBank::Bank1);
    if (root->hasProperty("activePage")) activePage_.store(juce::jlimit(0, 3, static_cast<int>(root->getProperty("activePage"))));
    if (root->hasProperty("followPlayhead")) followPlayhead_.store(static_cast<bool>(root->getProperty("followPlayhead")));
    if (root->hasProperty("xfaderValue")) xfaderValue_.store(protocol::clampMidi8(static_cast<int>(root->getProperty("xfaderValue"))));
    if (root->hasProperty("xfaderTarget"))
        xfaderTarget_.store(static_cast<CrossfaderTarget>(juce::jlimit(0, 2, static_cast<int>(root->getProperty("xfaderTarget")))));
    if (root->hasProperty("patternPresetId")) patternPresetId_ = root->getProperty("patternPresetId").toString();

    if (auto* chase = root->getProperty("chaseSettings").getDynamicObject())
    {
        chaseSettings_.mode = static_cast<LedChaseMode>(juce::jlimit(0, 4, static_cast<int>(chase->getProperty("mode"))));
        chaseSettings_.gatePercent = juce::jlimit(15, 95, static_cast<int>(chase->getProperty("gatePercent")));
        chaseSettings_.autoSelectOnKnobTurn = static_cast<bool>(chase->getProperty("autoSelectOnKnobTurn"));
        chaseSettings_.syncOnEveryEvent = static_cast<bool>(chase->getProperty("syncOnEveryEvent"));
        chaseSettings_.midiOutChannel = protocol::clampChannel(static_cast<int>(chase->getProperty("midiOutChannel")));
        chaseSettings_.autoDetectChannel = static_cast<bool>(chase->getProperty("autoDetectChannel"));
        chaseSettings_.ledOnValue = static_cast<int>(chase->getProperty("ledOnValue")) == 1 ? 1 : 127;
        chaseSettings_.paceMs = juce::jlimit(0, 8, static_cast<int>(chase->getProperty("paceMs")));
        chaseSettings_.beatRingPulse = static_cast<bool>(chase->getProperty("beatRingPulse"));
        if (chase->hasProperty("encoderMode"))
            chaseSettings_.encoderMode = static_cast<EncoderMode>(juce::jlimit(0, 1, static_cast<int>(chase->getProperty("encoderMode"))));
        if (chase->hasProperty("transportBackend"))
            chaseSettings_.transportBackend = static_cast<TransportBackend>(juce::jlimit(0, 3, static_cast<int>(chase->getProperty("transportBackend"))));
        if (chase->hasProperty("midiNoteOutEnabled"))
            chaseSettings_.midiNoteOutEnabled = static_cast<bool>(chase->getProperty("midiNoteOutEnabled"));
        if (chase->hasProperty("midiNotePerLaneChannels"))
            chaseSettings_.midiNotePerLaneChannels = static_cast<bool>(chase->getProperty("midiNotePerLaneChannels"));
        if (chase->hasProperty("midiNoteGlobalChannel"))
            chaseSettings_.midiNoteGlobalChannel = protocol::clampChannel(static_cast<int>(chase->getProperty("midiNoteGlobalChannel")));
    }

    SavedPattern active;
    if (varToPattern(root->getProperty("activePattern"), active))
    {
        for (size_t i = 0; i < 8; ++i)
        {
            tracks_[i].muted = active.tracks[i].muted;
            tracks_[i].stepLength = active.tracks[i].stepLength;
            tracks_[i].steps = active.tracks[i].steps;
            tracks_[i].velocities = active.tracks[i].velocities;
            tracks_[i].params = active.tracks[i].params;
            tracks_[i].midiNote = protocol::clampMidi7(active.tracks[i].midiNote);
            tracks_[i].outputRoute = active.tracks[i].outputRoute;
        }
    }

    if (const auto* bank = root->getProperty("savedPatterns").getArray())
    {
        savedPatterns_.clear();
        for (const auto& item : *bank)
        {
            SavedPattern p;
            if (varToPattern(item, p))
                savedPatterns_.push_back(std::move(p));
        }
    }
}

void SequencerEngine::advanceClock(double sampleRate,
                                   int numSamples,
                                   bool hasHostPlayHead,
                                   bool hostPlaying,
                                   bool hasHostBpm,
                                   double hostBpm,
                                   bool hasHostPpq,
                                   double hostPpq,
                                   bool syncToHost,
                                   std::vector<StepHit>& outHits,
                                   std::vector<VisualStepEvent>& outVisualEvents)
{
    outHits.clear();
    outVisualEvents.clear();

    const bool useHostSync = syncToHost && hasHostPlayHead;
    hostSyncActive_.store(useHostSync);

    const double activeBpm = (useHostSync && hasHostBpm && hostBpm > 20.0)
        ? juce::jlimit(20.0, 400.0, hostBpm)
        : static_cast<double>(bpm_.load());
    effectiveBpm_.store(activeBpm);

    // Standard VST3/AU behavior: when synced to a DAW host playhead, start/stop follows the host 1:1.
    const bool playing = useHostSync ? hostPlaying : isPlaying_.load();
    effectivePlaying_.store(playing);

    if (!playing)
    {
        if (wasPlaying_)
            currentStep_.store(-1);
        wasPlaying_ = false;
        wasHostPpq_ = false;
        sampleAccum_ = 0.0;
        nextGlobalStep_ = 0;
        expectedNextPpq_ = 0.0;
        return;
    }

    const double safeRate = std::max(1.0, sampleRate);
    const double sixteenthSec = 60.0 / std::max(20.0, activeBpm) / 4.0;
    const double swingRatio = static_cast<double>(swing_.load()) / 100.0;

    std::array<SampleTrack, 8> snap;
    {
        const juce::ScopedTryLock sl(lock_);
        if (!sl.isLocked()) return;
        snap = tracks_;
    }

    auto emitStep = [&](int step, int sampleOffset, double stepDurSec)
    {
        currentStep_.store(step);
        outVisualEvents.push_back({ step, stepDurSec });

        for (size_t ti = 0; ti < 8; ++ti)
        {
            const auto& t = snap[ti];
            const int localIdx = step % t.lengthInt();
            if (!t.muted && t.steps[static_cast<size_t>(localIdx)])
            {
                outHits.push_back({ static_cast<int>(ti), sampleOffset, t.velocities[static_cast<size_t>(localIdx)] });
            }
        }
    };

    // Preferred DAW path: lock tightly to host PPQ beat position with drift-free swung 16ths
    if (useHostSync && hasHostPpq && numSamples > 0)
    {
        const double beatsPerSec = activeBpm / 60.0;
        const double blockBeats = (static_cast<double>(numSamples) / safeRate) * beatsPerSec;
        const double ppqStart = hostPpq;
        const double ppqEnd = ppqStart + std::max(0.0, blockBeats);

        auto stepStartPpq = [swingRatio](int64_t stepIdx) -> double
        {
            const int64_t pairIdx = (stepIdx >= 0) ? (stepIdx / 2) : ((stepIdx - 1) / 2);
            const bool isOdd = (stepIdx & 1) != 0;
            const double pairBase = static_cast<double>(pairIdx) * 0.5;
            return isOdd ? (pairBase + 0.25 * (1.0 + swingRatio * 0.5)) : pairBase;
        };

        auto stepDurationPpq = [swingRatio](int64_t stepIdx) -> double
        {
            const bool isOdd = (stepIdx & 1) != 0;
            return isOdd ? (0.25 * (1.0 - swingRatio * 0.5)) : (0.25 * (1.0 + swingRatio * 0.5));
        };

        auto stepIndexAtOrAfter = [&stepStartPpq](double ppq) -> int64_t
        {
            const double target = ppq - 1e-5;
            const int64_t approxPair = static_cast<int64_t>(std::floor(target / 0.5));
            int64_t idx = approxPair * 2;
            while (stepStartPpq(idx) < target)
                ++idx;
            return idx;
        };

        if (!wasPlaying_ || !wasHostPpq_ || std::abs(ppqStart - expectedNextPpq_) > 0.05)
        {
            wasPlaying_ = true;
            wasHostPpq_ = true;
            nextPpqStep_ = stepIndexAtOrAfter(ppqStart);
        }

        // Guard against any extreme edge case by bounding steps emitted per buffer
        int guard = 0;
        while (guard++ < 32)
        {
            const double stepPpq = stepStartPpq(nextPpqStep_);
            if (stepPpq >= ppqEnd)
                break;

            const double deltaBeats = stepPpq - ppqStart;
            const int sampleOffset = juce::jlimit(
                0,
                numSamples - 1,
                static_cast<int>(std::llround((deltaBeats / beatsPerSec) * safeRate)));

            const int globalStep = static_cast<int>(((nextPpqStep_ % protocol::kMaxSteps) + protocol::kMaxSteps) % protocol::kMaxSteps);
            const double stepDurSec = std::max(0.04, stepDurationPpq(nextPpqStep_) / beatsPerSec);

            emitStep(globalStep, sampleOffset, stepDurSec);
            ++nextPpqStep_;
        }

        expectedNextPpq_ = ppqEnd;
        return;
    }

    // Fallback path: internal free-running accumulator (Standalone, DAW Sync off, or host without PPQ)
    if (!wasPlaying_ || wasHostPpq_)
    {
        wasPlaying_ = true;
        wasHostPpq_ = false;
        sampleAccum_ = 0.0;
        nextGlobalStep_ = 0;
    }

    int cursor = 0;
    while (cursor < numSamples)
    {
        if (sampleAccum_ <= 0.0)
        {
            const int step = nextGlobalStep_;
            const bool isEven = (step % 2) == 0;
            const double stepDurSec = std::max(0.04,
                                               isEven ? sixteenthSec * (1.0 + swingRatio * 0.5)
                                                      : sixteenthSec * (1.0 - swingRatio * 0.5));

            emitStep(step, cursor, stepDurSec);

            sampleAccum_ += stepDurSec * safeRate;
            nextGlobalStep_ = (nextGlobalStep_ + 1) % protocol::kMaxSteps;
        }

        const double remainingInBlock = static_cast<double>(numSamples - cursor);
        if (sampleAccum_ <= remainingInBlock)
        {
            cursor += std::max(1, static_cast<int>(std::ceil(sampleAccum_)));
            sampleAccum_ = 0.0;
        }
        else
        {
            sampleAccum_ -= remainingInBlock;
            break;
        }
    }
}

} // namespace nocturn
