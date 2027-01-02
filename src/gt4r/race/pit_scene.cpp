#include "gt4r/race/pit_scene.h"

#include "gt4r/race/pit_gantries.h"

#include "gt4r/formats/model/car_model.h"
#include "gt4r/formats/model/mdls.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <optional>

namespace gt4r::race {

namespace {

namespace scene = gt3r::scene;
using render::Mat4;

constexpr float kPi = 3.14159265f;
// The program's own rounded headings.
constexpr float kFromLeft = 1.57075f, kFromRight = 4.71224976f;
float eased(float t) { return t * t * (3 - 2 * t); }
constexpr float kScale = 0.939999998f; // the crew's size (0x3D1BE0)
constexpr float kHub = 0.459999949f;   // the height the motions have a wheel's middle at

const char* const kSequences[PitScene::kMen] = {"tiremanLF_1seq", "tiremanRF_1seq", "tiremanLR_1seq", "tiremanRR_1seq", "fuelman_1seq", "lollipopman_1seq"};

constexpr float kMark = 0.05f;           // a mark is shorter (two frames, 1/30 s)
constexpr float kMarkEnd = 1 / 60000.0f; // its last frame: this far before its end (an entry's end is the next one's start)

} // namespace

float PitScene::hold_at_mark(const menu::SkeletonMotion::Sequence& q, float before, float t, int want) {
    const auto* e = q.at(t);
    if (!e || e->number != want || e->duration >= kMark) return t;
    const float end = std::max(e->start, e->start + e->duration - kMarkEnd);
    // Going round: back to its start from later in it. Coming in from the movement before, the clock runs on to the end.
    return q.at(before) == e && t < before ? end : std::min(t, end);
}

PitScene::PitScene(render::GpuContext* ctx, ByteSpan file) : ctx_(ctx) {
    // Sections (u32 offsets from 0x04): 1 the crew's motions, 2 the cameras', 3 the crew, 4 their shadow.
    if (file.size() < 0x14) throw FormatError("pit file too short");
    const u32 motions = rd32(file, 4), crew = rd32(file, 12);
    if (motions >= file.size() || crew >= file.size()) throw FormatError("pit file: section out of range");
    std::map<std::string, menu::SkeletonMotion::Name> names;
    motions_ = menu::SkeletonMotion::parse_all(file.subspan(motions), names);
    for (int k = 0; k < kMen; ++k) {
        const auto it = names.find(kSequences[k]);
        if (it == names.end() || it->second.sequence < 0 || size_t(it->second.object) >= motions_.size()) throw FormatError("pit file: a crew's motion is missing");
        seq_[k] = {it->second.object, it->second.sequence};
    }
    // When a wheel is off its hub and on it again (0x3CEB90: the named entries' starts and the program's own times).
    static constexpr float kRelease[4] = {0.716666639f, 1.26666665f, 0.399999976f, 0.48333332f};
    static constexpr float kFix[4] = {1.89999998f, 2.43333316f, 2.16666675f, 2.3499999f};
    for (int k = 0; k < 4; ++k) {
        const auto& q = motions_[size_t(seq_[k].object)].sequences[size_t(seq_[k].sequence)];
        release_[0][k] = release_[1][k] = fix_[0][k] = fix_[1][k] = -1;
        for (const auto& e : q.entries) {
            if (e.name == "release") release_[0][k] = e.start + kRelease[k], release_[1][k] = release_[0][k] + 0.166666657f;
            if (e.name == "fix") fix_[0][k] = e.start + kFix[k], fix_[1][k] = fix_[0][k] + 0.166666657f;
        }
        gun_[0][k] = gun_[1][k] = -1;
        for (float t = 0; t < q.length; t += 1 / 60.0f)
            if (motions_[size_t(seq_[k].object)].events(seq_[k].sequence, "wheel_gun", t, t + 1 / 60.0f, 1 / 60.0f) > 0) {
                if (gun_[0][k] < 0) gun_[0][k] = t;
                gun_[1][k] = t;
            }
        const auto nodes = motions_[size_t(seq_[k].object)].nodes(motions_[size_t(seq_[k].object)].pose(seq_[k].sequence, 0, 0), Mat4::identity());
        if (const auto it = nodes.find("tire1"); it != nodes.end()) tire1_z_[k] = it->second.m[14];
    }
    if (const u32 cams = rd32(file, 8); cams && cams < file.size() && menu::SkeletonMotion::is_motion(file.subspan(cams)))
        cameras_ = menu::SkeletonMotion::parse_all(file.subspan(cams), camera_names_);
    build_set(file.subspan(crew), bones_, symbols_, skin_, skinned_, models_, "pit crew", &suits_);
    light_skin_ = skin_;
    light_skin_.reshape(bare_limb);
    if (const u32 shadow = rd32(file, 16); shadow && shadow < file.size() && mdls::is_mdls(file.subspan(shadow)))
        build_set(file.subspan(shadow), shadow_bones_, shadow_symbols_, shadow_skin_, shadow_skinned_, shadow_models_, "pit crew's shadow");
}

void PitScene::build_set(ByteSpan set, std::vector<mdls::Bone>& bones, std::vector<mdls::Symbol>& symbols, FigureSkin& skin, int& skinned,
                         std::vector<std::unique_ptr<render::GpuModel>>& models, const char* name, std::vector<Suit>* suits) {
    if (!mdls::is_mdls(set)) throw FormatError("pit file without its crew");
    bones = mdls::read_bones(set);
    symbols = mdls::read_symbols(set);
    for (const mdls::Symbol& s : symbols)
        if (s.name == "SKINNING") skinned = int(s.value);
    const u32 count = mdls::read_header(set).models;
    models.resize(count);
    if (!ctx_) return;
    mdls::Converted converted(set, mdls::Scene{});
    for (u32 i = 0; i < count; ++i) {
        gt3r::gtm1::Options o;
        o.node = int(i);
        o.program_alpha_test = true;
        o.weighted_reflection = true; // (the helmets' shine, added by their picture's alpha: drawn plain it hides the goggles and the face)
        o.gs_mip_levels = true;
        scene::Model m = converted.build(o, name);
        bool any = false;
        for (const scene::Mesh& mesh : m.meshes) any |= !mesh.indices.empty();
        if (!any) continue;
        if (int(i) == skinned) skin = FigureSkin(m.meshes, mdls::SkinTable::of(set));
        if (suits)
            for (size_t t = 0; t < m.textures.size(); ++t)
                if (is_crew_suit(m.textures[t])) suits->push_back({i, t, m.textures[t]});
        if (suits && std::any_of(symbols.begin(), symbols.end(), [&](const mdls::Symbol& s) { return s.value == i && s.name == "LoliPop"; }))
            for (scene::Texture& t : m.textures)
                if (is_crew_sign(t)) t = crew_sign();
        models[i] = std::make_unique<render::GpuModel>(*ctx_, m);
    }
}

// The crew's models in an outfit, made when it is first drawn: those without the suit's picture stay null (models_ has them).
const std::vector<std::unique_ptr<render::GpuModel>>& PitScene::dressed(int dress) {
    auto& made = dressed_[size_t(dress)];
    if (!made.empty() || !ctx_) return made;
    made.resize(models_.size());
    for (size_t i = 0; i < models_.size(); ++i) {
        std::vector<scene::Texture> pictures;
        std::vector<size_t> at;
        for (const Suit& s : suits_)
            if (s.model == i) pictures.push_back(crew_suit(s.own, dress % kCrewOutfits, dress >= kCrewOutfits)), at.push_back(s.texture);
        if (!models_[i] || pictures.empty()) continue;
        std::vector<render::GpuModel::Picture> list;
        for (size_t k = 0; k < pictures.size(); ++k) list.push_back({at[k], &pictures[k]});
        made[i] = std::make_unique<render::GpuModel>(*ctx_, *models_[i], list);
    }
    return made;
}

void PitScene::read_car_file(ByteSpan file, CarSizes& s) {
    const car::CarFile car = car::CarFile::parse(file);
    if (!car.info || car.info + 0x58 > file.size()) throw FormatError("car file without an info block");
    const u32 parts = rd32(file, car.info + 0x50);
    if (!parts || parts + 0xC4 > file.size()) throw FormatError("car file without a parts block");
    const auto v = [&](size_t at) {
        float f[3];
        std::memcpy(f, file.data() + at, 12);
        return render::Vec3{f[0], f[1], f[2]};
    };
    s.flags = rd16(file, car.info);
    s.filler = v(parts + 0xAC);
    s.filler_axis = v(parts + 0xB8);
    s.seat = v(parts + 0x34);
    s.known = true;
}

std::bitset<kMaxRaceCars> PitScene::hidden_at_boxes(std::span<const Visit> visits, std::span<const CarState> cars,
                                                     std::span<const CarSizes> sizes, size_t focus) {
    std::bitset<kMaxRaceCars> hidden;
    for (const Visit& a : visits) {
        if (!a.hold) continue;
        const CarState& parked = cars[a.car];
        const CarSizes& s = sizes[a.car];
        for (const Visit& b : visits) {
            if (a.box != b.box || a.car == b.car || (b.hold && a.car > b.car)) continue;
            // A shared assignment alone is no reason to hide a car. Check the bodies in
            // the parked car's frame so a car becomes visible as soon as it clears the box.
            const CarSizes& t = sizes[b.car];
            const Vec3& p = cars[b.car].position;
            const float dx = p.x - parked.position.x, dz = p.z - parked.position.z;
            const float along = dx * parked.forward.x + dz * parked.forward.z;
            const float across = dx * parked.right.x + dz * parked.right.z;
            if (along >= s.front + t.rear || -along >= s.rear + t.front || std::abs(across) >= (s.width + t.width) * 0.5f) continue;
            // Keep the departing car in view until it clears the next one. Of two
            // parked cars, show the one closer to release, then the lower car number.
            const bool prefer_b = b.leaving || (b.hold && b.hold < a.hold);
            if (b.car == focus || (a.car != focus && prefer_b)) hidden.set(a.car);
            else hidden.set(b.car);
        }
    }
    return hidden;
}

void PitScene::place_car(Car& out, const CarVisual& visual, const race::CarState& s) {
    out.body = visual.body_matrix(s);
    out.position = {s.position.x, s.position.y, s.position.z};
    out.right = {s.right.x, s.right.y, s.right.z}, out.up = {s.up.x, s.up.y, s.up.z}, out.back = {-s.forward.x, -s.forward.y, -s.forward.z};
    out.velocity = {s.velocity.x, s.velocity.y, s.velocity.z};
    const render::Vec3 at{out.body.m[12], out.body.m[13], out.body.m[14]};
    for (int w = 0; w < 4; ++w) {
        const auto& c = s.wheels[w].center;
        const render::Vec3 d{c.x - at.x, c.y - at.y, c.z - at.z};
        out.hub[w] = {render::dot(d, {out.body.m[0], out.body.m[1], out.body.m[2]}), render::dot(d, {out.body.m[4], out.body.m[5], out.body.m[6]}),
                      render::dot(d, {out.body.m[8], out.body.m[9], out.body.m[10]})};
        out.steer[w] = s.wheels[w].steer, out.spin[w] = s.wheels[w].spin;
    }
}

void PitScene::set_car(size_t i, const CarSizes& s) {
    if (cars_.size() <= i) cars_.resize(i + 1);
    cars_[i].sizes = s;
}

void PitScene::reset() {
    for (Stop& c : cars_) {
        const CarSizes s = c.sizes;
        c = {};
        c.sizes = s;
    }
    seed_ = 1;
    hose_ = false;
}

float PitScene::random(float lo, float hi) {
    seed_ = seed_ * 0x900D309u + 1;
    return lo + (hi - lo) * (float(seed_ >> 8) / 16777216.0f);
}

// Where the motion is sent (0x3CF6F0, 0x3CF730, 0x3CF780).
int PitScene::number(const Stop& c, int k) const {
    const int s = c.stage;
    if (s <= 0 || s >= 6) return -1;
    if (k < 4) return s == 1 ? 0 : s == 2 ? 1 : 2;
    if (k == 4) {
        if (s < 3) return 0;
        if (s == 3) return c.now.refuelling ? 1 : c.fuelled ? 2 : 0;
        return 2;
    }
    if (s == 1) return 0;
    bool done = true;
    for (int w = 0; w < 4; ++w) done &= c.men[size_t(w)].idle || c.men[size_t(w)].done;
    if (done && s < 5) return 2;
    return s < 4 ? 1 : 3;
}

// The men at their wheels (0x3CDFD8 → 0x3CD620).
void PitScene::working_places(Stop& c) {
    for (int k = 0; k < 4; ++k) {
        const float half = c.sizes.tire_width[k / 2] * 0.5f;
        Man& m = c.men[size_t(k)];
        m.pos = {k & 1 ? c.now.hub[k].x + half : c.now.hub[k].x - half, 0, c.now.hub[k].z};
        m.heading = k & 1 ? kFromRight : kFromLeft;
    }
}

// Beside the lane until the car is in its box (0x3CDB20).
void PitScene::waiting_places(Stop& c) {
    working_places(c);
    auto& m = c.men;
    m[0].pos.x = m[2].pos.x = std::min(m[0].pos.x, m[2].pos.x);
    m[1].pos.x = m[3].pos.x = std::max(m[1].pos.x, m[3].pos.x);
    if (c.sizes.flags & 0x10) { // (the file's pit on the right)
        m[0].pos.x -= 1;
        m[1].pos.x += random(0.1f, 0.25f);
        m[2].pos.x -= 1;
        m[3].pos.x += random(0.6f, 0.7f);
    } else {
        m[0].pos.x -= random(0.1f, 0.25f);
        m[1].pos.x += random(0.1f, 0.25f);
        m[2].pos.x -= random(0.6f, 0.7f);
        m[3].pos.x += random(0.6f, 0.7f);
    }
}

// The man with the fuel beside the filler (0x3CE4A0), further out until the car is in its box (0x3CE930).
void PitScene::fuel_place(Stop& c, bool waiting) {
    Man& m = c.men[4];
    const CarSizes& s = c.sizes;
    const float nx = -s.filler_axis.x, nz = -s.filler_axis.z, px = s.filler_axis.x, pz = s.filler_axis.z;
    const float most = std::max(std::max(nx, nz), std::max(px, pz));
    const int side = most == nx ? 0 : most == nz ? 1 : most == px ? 2 : 3;
    const float out = random(1.0999999f, 1.19999993f);
    constexpr float kClear = 0.449999988f, kAside = 0.49999997f;
    if (side == 0 || side == 2) {
        // Beside the car, clear of the men at its wheels.
        const int front = side == 0 ? 1 : 0, rear = side == 0 ? 3 : 2;
        const float zf = c.men[size_t(front)].pos.z, zr = c.men[size_t(rear)].pos.z;
        float z = s.filler.z;
        const auto aside = [&](float at) {
            if (std::fabs(z - at) < kClear) z = at < z ? at + kAside : at - kAside;
        };
        aside(side == 0 ? zf : zf);
        aside(zr);
        if (std::fabs(z - zf) < kClear) z = (zf + zr) * 0.5f;
        const float turn = std::clamp(std::atan2(z - s.filler.z, 0.1f), -0.523583293f, 0.523583293f);
        if (side == 0) {
            m.pos = {s.width * 0.5f + 0.1f, 0, z};
            m.heading = kFromRight - turn;
            if (waiting) m.pos.x = m.pos.x + 0.1f + out;
        } else {
            m.pos = {-s.width * 0.5f - 0.1f, 0, z};
            m.heading = turn + kFromLeft;
            if (waiting) m.pos.x = m.pos.x - 0.1f - out;
        }
    } else if (side == 1) {
        m.pos = {s.filler.x, 0, s.rear + 0.1f};
        m.heading = 3.1415f;
        if (waiting) {
            m.pos = {c.now.hub[3].x + 0.1f + out, 0, c.now.hub[3].z + 0.75f};
            m.heading = kFromRight;
        }
    } else {
        if (waiting) {
            m.pos = {s.filler.x, 0, -0.1f - s.front - out};
            m.heading = 0;
        }
    }
}

// The scene's state of a box (0x3D0DF0).
void PitScene::place(Stop& c, int stage) {
    const Car& n = c.now;
    const render::Vec3 at{n.body.m[12], n.body.m[13], n.body.m[14]};
    if (c.phase == 0 && stage == 0) {
        c.phase = 1;
        for (float& s : c.spin) s = 0;
    }
    if (c.phase == 1) {
        if (!n.has_box) return;
        c.place = n.box;
        c.heading = n.box_heading;
        waiting_places(c);
        fuel_place(c, true);
        // The man with the sign, ahead of the car (0x3CEB90; the file's pit on the right).
        c.men[5].pos = {std::max(c.sizes.width * 0.5f, 1.70799994f), 0, -1 - c.sizes.front};
        c.men[5].heading = 0;
        c.phase = 2;
    } else if (c.phase == 2) {
        if (stage < 2) return;
        c.from = c.place, c.step_in = n.booms ? 0.0f : 1.0f;
        for (Man& m : c.men) m.from = m.pos;
        c.place.x = at.x, c.place.z = at.z;
        for (int w = 0; w < 4; ++w) c.spin[w] = n.spin[w];
        working_places(c);
        fuel_place(c, false);
        c.phase = 4;
    } else if (c.phase == 4) {
        if (stage < 4 && stage > 0) {
            c.place.x = at.x, c.place.z = at.z;
            c.parted = n.body;
            for (int w = 0; w < 4; ++w) c.parted_hub[w] = n.hub[w];
        } else {
            c.phase = 5;
        }
    } else if (c.phase == 5) {
        c.phase = 0;
    }
}

menu::SkeletonMotion::Pose PitScene::pose_of(const Stop& c, int k) const {
    // The tires' men take a wheel of the car's size: between the motion's two for 827 mm and 456 mm across (0x3CC980).
    float mix = 0;
    if (k < 4) mix = std::clamp(1.0f - ((c.sizes.tire_radius[k / 2] * 2 - 0.45599997f) / 0.370999992f), 0.0f, 1.0f);
    return motions_[size_t(seq_[k].object)].pose(seq_[k].sequence, c.men[size_t(k)].time, mix);
}

void PitScene::step(std::span<const Car> cars, int shown, float dt, const std::function<void(const char*)>& sound) {
    hose_ = false;
    for (size_t i = 0; i < cars.size() && i < cars_.size(); ++i) {
        Stop& c = cars_[i];
        // The tires-on bit can stay set across unheard steps of a replay. The jack drops only on its leading edge.
        if (int(i) == shown && sound && (cars[i].service & 0x200) && !(c.now.service & 0x200)) sound("jackdown");
        c.now = cars[i];
        // (The box's place and heading are read once, a car on the lane needs no more.)
        c.was = c.stage;
        c.stage = c.now.stage;
        if (c.stage != c.was)
            for (Man& m : c.men) m.idle = m.idle_next;
        if (c.stage != c.was && c.stage != 0 && c.stage != c.was + 1) {
            // Stages passed over (0x3CD430): the motions begin at the stage's number, the places come in turn.
            for (int k = 0; k < kMen; ++k) c.men[size_t(k)].time = motions_[size_t(seq_[k].object)].sequences[size_t(seq_[k].sequence)].start_of(number(c, k));
            for (int s = 0; s <= c.stage; ++s) place(c, s);
        }
        place(c, c.stage);
        c.step_in = std::min(c.step_in + dt / 0.9f, 1.0f);
        // Nobody at a wheel that is not changed, nobody with the fuel when none is wanted, nobody at all round a car on
        // its way out (0x35BD10); they go when the stage changes.
        if (c.stage == 1 && c.was != 0 && c.now.kind >= 2 && c.now.kind <= 4) {
            bool front = false, rear = false, fuel = false;
            if (c.now.kind != 4) {
                const u16 v = c.now.service;
                if (v & 0x11) {
                    front = rear = (v & 6) != 0;
                    fuel = (v & 10) != 0;
                } else {
                    front = (v & 0x40) != 0;
                    rear = (v & 0x80) != 0;
                    fuel = (v & 0x100) != 0;
                }
            }
            if (!front) c.men[0].idle_next = c.men[1].idle_next = true;
            if (!rear) c.men[2].idle_next = c.men[3].idle_next = true;
            if (!fuel) c.men[4].idle_next = true;
            if (c.now.kind == 4) c.men[5].idle_next = true;
        }
        for (int k = 0; k < kMen; ++k) {
            Man& m = c.men[size_t(k)];
            const int want = number(c, k);
            const auto& motion = motions_[size_t(seq_[k].object)];
            const auto& q = motion.sequences[size_t(seq_[k].sequence)];
            if (k == 4 && c.now.refuelling) c.fuelled = true;
            if (want < 0) {
                m.time = 0;
                m.idle_next = false;
                m.done = false;
                if (k == 4) c.fuelled = false;
                if (k < 4) c.turn_out[k] = 1, c.turn_in[k] = 0, c.sway[k] = {};
                continue;
            }
            if (k < 4 && !m.done) {
                const auto* e = q.at(m.time);
                for (const auto& x : q.entries)
                    if (&x < e && x.name == "tire_end") m.done = true;
            }
            bool move = true;
            if (k == 4) {
                // The nozzle goes as far as the filler is low, waits there and comes back the way it went (0x3CFA98).
                const auto* e = q.at(m.time);
                if (e && e->name == "refuel") {
                    // (The car's height is the course's own, not over the road.)
                    const float height = c.now.position.y + c.sizes.filler.y;
                    const float part = std::clamp((height - 0.611999989f) / 0.289999962f, 0.00999999978f, 0.98999995f);
                    const float end = e->start + e->duration;
                    if (want < 2) {
                        if (e->start + (end - e->start) * part < m.time) {
                            move = false;
                            if (int(i) == shown) hose_ = true;
                        }
                    } else {
                        m.time = m.time + (end - m.time) * 2 - dt;
                    }
                }
            }
            if (k < 4) {
                const float t = m.time;
                float &out = c.turn_out[k], &in = c.turn_in[k];
                if (t < release_[0][k]) out = 1, in = 0;
                else if (t < release_[1][k]) out = (release_[1][k] - t) / (release_[1][k] - release_[0][k]), in = 0;
                else if (t < fix_[0][k]) out = 0, in = 0;
                else if (t < fix_[1][k]) out = 0, in = 1 - (fix_[1][k] - t) / (fix_[1][k] - fix_[0][k]);
                else out = 0, in = 1;
            }
            const bool hose_changed = k == 4 && (want == 1) != c.was_refuelling;
            if (k == 4) c.was_refuelling = want == 1;
            // (The tank's own sound as the refuelling begins and ends.)
            if (hose_changed && !m.idle && int(i) == shown && sound) sound("oiltank");
            if (!move || m.idle) continue;
            const float before = m.time;
            const float worked = c.stage == 3 && k < 4 ? dt * c.now.pace : dt;
            m.time = q.advance(before, worked, want);
            // Ours: a nut in trouble keeps him at it, his gun going on and off it.
            if (k < 4 && c.stage == 3 && c.now.trouble == k && gun_[c.now.trouble_on][k] >= 0) {
                const float from = gun_[c.now.trouble_on][k] - 0.02f, to = from + 0.5f;
                if (before >= from && before <= to + 0.1f) {
                    if (m.back) m.time = before - worked;
                    if (m.time > to) m.time = to, m.back = true;
                    if (m.time < from) m.time = from, m.back = false;
                }
            } else {
                m.back = false;
            }
            m.time = hold_at_mark(q, before, m.time, want);
            if (k < 4) {
                // The air hose's swing (0x3CF938), pushed by the motion's own values.
                const auto p = pose_of(c, k);
                float ax = motion.named("cable_accel_x", p, 0), az = motion.named("cable_accel_z", p, 0);
                if (std::fabs(ax) < 0.00999999978f) ax = 0;
                if (std::fabs(az) < 0.00999999978f) az = 0;
                Stop::Sway& w = c.sway[k];
                w.vx += ((ax - w.x * 10) - w.vx * 2.58999991f) * dt;
                w.vz += ((az - w.z * 10) - w.vz * 2.58999991f) * dt;
                w.x += w.vx * dt, w.z += w.vz * dt;
                if (std::fabs(w.x) >= 1) w.x = w.x < 0 ? -1.0f : 1.0f, w.vx = 0;
                if (std::fabs(w.z) >= 1) w.z = w.z < 0 ? -1.0f : 1.0f, w.vz = 0;
            }
            if (int(i) != shown || !sound) continue;
            static constexpr const char* kChannels[4][2] = {
                {"wheel_gun", "wheelgun"}, {"wheel_nut", "dropnut"}, {"tire_sound2", "droptire"}, {"jack_up", "jackup"}};
            for (const auto& ch : kChannels)
                if (motion.events(seq_[k].sequence, ch[0], before, m.time, dt) > 0) sound(ch[1]);
        }
        step_camera(c, dt);
        step_leaving(c);
    }
}

// The number the camera is sent to (0x3CBD00): 4 on the lane, 8 near the box, 12 / 14 / 16 at the work (the tires, the fuel
// alone, all the wheels on or none to change), 20 leaving, -1 none.
int PitScene::camera_number(const Stop& c, bool& cut) const {
    cut = false;
    if (c.stage <= 0) return -1;
    const render::Vec3 d = c.now.position - c.now.box;
    const float far2 = render::dot(d, d);
    if (c.stage == 1) {
        if (c.stopping || c.camera_number == 8) return 8;
        return c.camera_number == 4 && far2 <= 25 ? 8 : 4;
    }
    if (c.stage < 5) {
        bool none = true, done = true;
        for (int k = 0; k < 4; ++k) none &= c.men[size_t(k)].idle, done &= c.men[size_t(k)].idle || c.men[size_t(k)].done;
        const int to = done || none ? 16 : c.stage < 3 ? 12 : 14;
        cut = to != c.camera_number && none;
        return to;
    }
    return c.camera_number != -1 && far2 <= 900 ? 20 : -1;
}

// A camera's point or direction in course space (0x3CB2C0): about the car as it moves (0), about the driver's head in it
// (6), about the box (1), over a wheel on the road where the car was at the cut (2 .. 5), about the car there (7).
bool PitScene::camera_point(const Stop& c, int kind, const render::Vec3& v, bool direction, render::Vec3& out) const {
    const Car& n = c.now;
    render::Vec3 p = v;
    const auto turned = [](const render::Vec3& a, float yaw) { return render::rotate_y(yaw).transform_point(a); };
    switch (kind) {
    case 0:
    case 6: {
        if (kind == 6 && !direction) {
            p = p + render::Vec3{c.sizes.seat.x, c.sizes.seat.y + 1, c.sizes.seat.z};
            p.y = std::min(p.y, 1.625f);
        }
        out = n.right * p.x + n.up * p.y + n.back * p.z;
        if (!direction) out = out + n.position;
        break;
    }
    case 7:
        out = turned(p, c.cut_yaw);
        if (!direction) out = out + c.cut_at;
        break;
    case 2:
    case 3:
    case 4:
    case 5: {
        const int w = kind - 2;
        if (!direction) p = p + c.hubs[w];
        out = turned(p, c.cut_yaw);
        if (!direction) out = out + render::Vec3{c.cut_at.x, n.box.y + c.sizes.tire_radius[w / 2], c.cut_at.z};
        break;
    }
    case 1:
        out = turned(p, n.box_heading);
        if (!direction) out = out + n.box;
        break;
    default: return false;
    }
    if (direction) {
        const float l = render::length(out);
        if (l * l >= 9.99999902e-05f) out = out * (1 / l);
    }
    return true;
}

bool PitScene::camera_eye(const Stop& c, float time, int pick, render::Vec3& eye, render::Vec3& target) const {
    const menu::SkeletonMotion& m = cameras_[0];
    const auto pose = m.pose(c.camera_sequence, time, float(pick));
    menu::SkeletonMotion::Camera cam;
    return m.camera(pose, cam) && camera_point(c, int(m.named("CameraCoord", pose, 0) + 0.5f), cam.eye, false, eye) &&
           camera_point(c, int(m.named("TargetCoord", pose, 0) + 0.5f), cam.target, false, target);
}

// How much of an entry's camera (0 .. 1) the scenery hides: each of a few moments counts when nothing around the target is seen.
float PitScene::hidden_share(const Stop& c, const menu::SkeletonMotion::Sequence::Entry& e, int pick) const {
    constexpr int kMoments = 6;
    int hidden = 0;
    Stop at = c;
    // (as step_camera cuts to it)
    at.cut_yaw = std::atan2(c.now.back.x, c.now.back.z), at.cut_at = c.now.position;
    for (int k = 0; k < kMoments; ++k) {
        const float t = float(k) / float(kMoments - 1);
        if (c.camera_number == 8) at.now.position = c.now.position + (c.now.box - c.now.position) * t; // (it rolls on to its box)
        render::Vec3 eye, target;
        if (!camera_eye(at, e.start + e.duration * 0.98f * t, pick, eye, target)) continue;
        const render::Vec3 d = target - eye;
        const float l = render::length(d);
        if (l < 1e-3f) continue;
        const render::Vec3 flat{-d.z / l, 0, d.x / l};
        constexpr float kAcross[5] = {0, -0.6f, 0.6f, 0, 0}, kHigher[5] = {0, 0, 0, 0.5f, 1.0f};
        bool all = true;
        for (int r = 0; r < 5 && all; ++r) all = blocked_(eye, target + flat * kAcross[r] + render::Vec3{0, kHigher[r], 0});
        hidden += all;
    }
    return float(hidden) / float(kMoments);
}

namespace {
enum OwnShot { kLaneShot, kArriveShot, kHighShot, kFrontShot, kRearShot, kFillerShot, kTroubleShot, kReleaseShot, kLeaveShot,
               kChaseShot, kRoofShot, kWheelShot, kCraneShot, kLongShot };
// How a car is filmed down the lane: from beside it, from behind, from its roof, along its flank, from a crane, from its box.
constexpr int kStyles[] = {kLaneShot, kChaseShot, kRoofShot, kWheelShot, kCraneShot, kLongShot};
constexpr int kStyleCount = int(std::size(kStyles));
constexpr int kArriveViews = 8;
bool aboard(int shot) { return shot == kRoofShot || shot == kWheelShot; }
} // namespace

// Ours: the view of the stop's moment. Down the lane with the car, its turning in from ahead of its box, the work from above and
// at the wheels and the filler in turn, whatever goes wrong as long as it does, the signal over the hood until the car rolls,
// and the car going.
int PitScene::own_shot(const Stop& c) const {
    const Car& n = c.now;
    const render::Vec3 d = n.position - n.box;
    const float away = std::sqrt(d.x * d.x + d.z * d.z);
    if (c.stage >= 5) return away < 1.3f ? kReleaseShot : kLeaveShot;
    if (c.stage == 1) return n.has_box && away < 13 ? kArriveShot : kLaneShot;
    if (c.stage == 2) return kArriveShot;
    if (n.release) return kReleaseShot;
    if (c.trouble_time < 1.0f) return c.trouble_wheel >= 0 ? kTroubleShot : kFillerShot;
    const bool front = !c.men[0].idle, rear = !c.men[2].idle;
    const float t = c.work_time;
    if (front || rear) {
        if (t < 2.8f) return front ? kFrontShot : kRearShot;
        if (t < 5.4f) return kHighShot;
        if (t < 8.4f) return rear ? kRearShot : kFrontShot;
    }
    // The fuel still running: the filler, then the whole of it, in turn.
    if (!n.refuelling) return kHighShot;
    return std::fmod((front || rear ? t - 8.4f : t) / 4.5f, 2.0f) < 1 ? kFillerShot : kHighShot;
}

// Its `pick`th place, `time` seconds after the cut; false past the last.
bool PitScene::own_view(const Stop& c, int shot, int pick, float time, OwnView& out) const {
    const Car& n = c.now;
    const float in = n.side < 0 ? -1.0f : 1.0f, lane = -in; // (towards the garages, towards the lane)
    const auto about = [&](int kind, const render::Vec3& v) {
        render::Vec3 p{0, 0, 0};
        camera_point(c, kind, v, false, p);
        return p;
    };
    const auto at_wheel = [&](int w, float turn) { // a wheel from outside, ahead of it or behind
        const render::Vec3& hub = c.hubs[w];
        const float side = w & 1 ? 1.0f : -1.0f;
        out.target = about(0, hub + render::Vec3{side * 0.15f, 0.12f, 0});
        out.eye = about(0, hub + render::Vec3{side * (1.5f - time * 0.03f), 0.62f, turn * (2.35f - time * 0.06f)});
        out.angle = 46 * kPi / 180;
    };
    const float drift = std::min(time, 8.0f);
    switch (shot) {
    case kLaneShot: {
        // (a pick each for the lane's stretches, the other side where a wall is in the way)
        const float ahead = pick % 2 ? 1.0f : -1.0f, side = pick < 2 ? lane : in;
        if (pick >= 4) return false;
        out.eye = about(0, {side * 2.3f, ahead < 0 ? 0.35f : 0.9f, ahead * 5.6f});
        out.target = about(0, {0, 0.2f, ahead < 0 ? -0.6f : -2.5f});
        out.angle = 44 * kPi / 180;
        return true;
    }
    case kChaseShot: {
        static constexpr float kEye[3][3] = {{0.7f, 1.55f, 6.4f}, {-0.7f, 1.55f, 6.4f}, {0.0f, 2.3f, 5.2f}};
        if (pick >= 3) return false;
        out.eye = about(0, {lane * kEye[pick][0], kEye[pick][1], kEye[pick][2]});
        out.target = about(0, {0, 0.7f, -4});
        out.angle = 46 * kPi / 180;
        return true;
    }
    case kRoofShot:
        // (over the driver's head, whatever the car's height)
        if (pick >= 1) return false;
        out.eye = about(0, {0, std::max(c.sizes.seat.y + 1.5f, 1.65f), std::min(c.sizes.seat.z, 0.6f)});
        out.target = about(0, {0, 0.55f, -8});
        out.angle = 50 * kPi / 180;
        return true;
    case kWheelShot: {
        if (pick >= 2) return false;
        const float side = pick == 0 ? in : lane, half = c.sizes.width * 0.5f;
        out.eye = about(0, {side * (half + 0.5f), 0.8f, 1.5f});
        out.target = about(0, {side * (half - 0.1f), 0.45f, -3});
        out.angle = 50 * kPi / 180;
        return true;
    }
    case kCraneShot: {
        static constexpr float kEye[3][3] = {{2.4f, 6.6f, 9.0f}, {2.0f, 4.6f, -8.5f}, {1.5f, 4.2f, 8.0f}};
        if (pick >= 3) return false;
        out.eye = about(0, {lane * kEye[pick][0], kEye[pick][1], kEye[pick][2]});
        out.target = about(0, {0, 0.2f, kEye[pick][2] > 0 ? -2.0f : 0.5f});
        out.angle = 42 * kPi / 180;
        return true;
    }
    case kLongShot: {
        // A long lens by the box, opening as the car comes.
        static constexpr float kEye[4][3] = {{5.2f, 1.7f, -9.5f}, {4.2f, 2.4f, -9.5f}, {6.2f, 2.0f, -8.0f}, {2.8f, 1.7f, -9.5f}};
        if (pick >= 4 || !n.has_box) return false;
        out.eye = about(1, {lane * kEye[pick][0], kEye[pick][1], kEye[pick][2]});
        out.target = about(0, {0, 0.35f, 0});
        out.angle = std::clamp(2 * std::atan(2.5f / std::max(render::length(out.target - out.eye), 1.0f)), 6 * kPi / 180, 42 * kPi / 180);
        return true;
    }
    case kArriveShot: {
        static constexpr float kEye[kArriveViews][3] = {{3.1f, 0.85f, -6.6f}, {3.4f, 1.9f, -6.0f}, {0.4f, 1.5f, -8.0f}, {-1.6f, 1.5f, -6.5f},
                                             {5.0f, 1.2f, -5.0f}, {5.2f, 1.9f, -2.5f}, {3.6f, 3.2f, -6.5f}, {0.9f, 0.75f, -8.5f}};
        if (pick >= kArriveViews) return false;
        out.eye = about(1, {lane * kEye[pick][0], kEye[pick][1], kEye[pick][2]});
        out.target = about(0, {0, 0.25f, 0});
        out.angle = 42 * kPi / 180;
        return true;
    }
    case kHighShot: {
        static constexpr float kEye[4][3] = {{4.6f, 3.3f, -4.4f}, {4.2f, 3.1f, 4.6f}, {3.2f, 2.9f, -4.6f}, {0.3f, 3.6f, -6.4f}};
        if (pick >= 4) return false;
        out.eye = about(1, {lane * kEye[pick][0], kEye[pick][1], kEye[pick][2] * (1 - drift * 0.045f)});
        out.target = about(0, {in * 0.2f, 0.25f, 0});
        out.angle = 54 * kPi / 180;
        return true;
    }
    case kFrontShot:
    case kRearShot: {
        // (the man with the sign stands ahead of the right front wheel, in any pit)
        if (pick >= 2) return false;
        if (shot == kRearShot) at_wheel((pick == 0 ? lane : in) > 0 ? 3 : 2, 1.0f);
        else at_wheel(pick, pick == 0 ? -1.0f : 1.0f);
        return true;
    }
    case kTroubleShot:
        if (pick >= 2 || c.trouble_wheel < 0) return false;
        at_wheel(c.trouble_wheel, (c.trouble_wheel >= 1) == (pick == 0) ? 1.0f : -1.0f);
        return true;
    case kFillerShot: {
        if (pick >= 3) return false;
        // (its axis points into the car; the eye between the car and the gantry's post)
        const render::Vec3 &f = c.sizes.filler, &a = c.sizes.filler_axis;
        const float side = std::fabs(a.x) > 0.3f ? (a.x < 0 ? 1.0f : -1.0f) : f.x < 0 ? -1.0f : 1.0f, end = f.z > 0 ? 1.0f : -1.0f;
        const auto of_body = [&](const render::Vec3& v) { return n.body.transform_point(v); };
        out.target = of_body({f.x + side * 0.25f, f.y + 0.15f, f.z});
        out.eye = of_body({f.x + side * (pick == 2 ? 0.9f : 1.45f), f.y + (pick == 2 ? 1.4f : 1.0f), f.z + (pick == 1 ? -end : end) * (2.9f - drift * 0.05f)});
        out.angle = 46 * kPi / 180;
        return true;
    }
    case kReleaseShot:
        // Over the hood, the signal that hangs from the gantry ahead (race/pit_gantries.h): the disc's own place, one of its
        // picks for the leaving car (pitcam_fuel_RL_seq, number 20).
        if (pick >= 1) return false;
        out.eye = about(0, {0, 2.0f, 1.4f}), out.target = about(0, {-0.1f, 0.9f, -3});
        out.angle = 40 * kPi / 180;
        return true;
    case kLeaveShot: {
        static constexpr float kEye[3][3] = {{-0.6f, 1.35f, 5.2f}, {1.8f, 1.6f, 5.0f}, {2.6f, 2.6f, 2.0f}};
        if (pick >= 3) return false;
        out.eye = about(1, {lane * kEye[pick][0], kEye[pick][1], kEye[pick][2]});
        out.target = about(0, {0, 0.3f, 0});
        out.angle = 40 * kPi / 180;
        return true;
    }
    default: return false;
    }
}

// How much of the car its crew hides from an eye (0 .. 1), the car at a place, each man as he stands in his motion now.
float PitScene::behind_crew(const Stop& c, const render::Vec3& eye, const render::Vec3& car) const {
    struct Body {
        float x, z, top;
    };
    std::array<Body, kMen> men;
    size_t count = 0;
    const float in = eased(c.step_in);
    const Mat4 root = render::translate(c.from + (c.place - c.from) * in) * render::rotate_y(c.heading);
    for (int k = 0; k < kMen; ++k) {
        const Man& m = c.men[size_t(k)];
        if (number(c, k) < 0 || m.idle) continue;
        const Mat4 at = root * render::translate(m.from + (m.pos - m.from) * in) * render::rotate_y(m.heading) * render::scale({kScale, kScale, kScale});
        const auto nodes = motions_[size_t(seq_[k].object)].nodes(pose_of(c, k), Mat4::identity());
        const auto skull = nodes.find("CRANIUM"), hips = nodes.find("PELVIS");
        if (skull == nodes.end() || hips == nodes.end()) continue;
        const Mat4 head = at * skull->second, hip = at * hips->second;
        men[count++] = {(head.m[12] + hip.m[12]) * 0.5f, (head.m[14] + hip.m[14]) * 0.5f, head.m[13] + 0.25f};
    }
    const Car& n = c.now;
    int hidden = 0, points = 0;
    for (const float x : {-0.45f, 0.0f, 0.45f})
        for (const float y : {0.35f, 0.9f})
            for (const float z : {-c.sizes.front * 0.9f, 0.0f, c.sizes.rear * 0.9f}) {
                render::Vec3 p = car + n.right * (x * c.sizes.width) + n.back * z;
                p.y = n.box.y + y;
                const float dx = p.x - eye.x, dz = p.z - eye.z, l2 = std::max(dx * dx + dz * dz, 1e-4f);
                ++points;
                for (size_t k = 0; k < count; ++k) {
                    const float t = ((men[k].x - eye.x) * dx + (men[k].z - eye.z) * dz) / l2;
                    if (t <= 0 || t >= 1) continue;
                    const float ax = eye.x + dx * t - men[k].x, az = eye.z + dz * t - men[k].z;
                    if (ax * ax + az * az > 0.28f * 0.28f || eye.y + (p.y - eye.y) * t > men[k].top) continue;
                    ++hidden;
                    break;
                }
            }
    return float(hidden) / float(points);
}

bool PitScene::own_camera(Stop& c, float dt, OwnView& out) {
    if (!c.now.booms) return false;
    if (c.stage == 3) c.work_time += dt;
    else if (c.stage < 3) c.work_time = 0;
    if (c.stage == 3 && (c.now.trouble >= 0 || c.now.trouble_fuel)) c.trouble_time = 0, c.trouble_wheel = c.now.trouble;
    else c.trouble_time = std::min(c.trouble_time + dt, 100.0f);
    const auto sees = [&](const OwnView& v) {
        if (!blocked_) return true;
        const render::Vec3 d = v.target - v.eye;
        const float l = std::max(render::length(d), 0.01f);
        const render::Vec3 flat{-d.z / l, 0, d.x / l};
        for (const float across : {-0.5f, 0.0f, 0.5f})
            if (blocked_(v.eye, v.target + flat * across + render::Vec3{0, 0.3f, 0})) return false;
        // (nor against a wall: the near cut would show what is behind it)
        return !blocked_(v.eye, v.eye + flat * 0.35f) && !blocked_(v.eye, v.eye + flat * -0.35f);
    };
    int shot = own_shot(c);
    c.own_time += dt;
    if (c.stage == 1) {
        // Each approach in its own way, never the last one's twice, and another after a few seconds of a long lane. By the car's
        // place as it comes in, so that a race run again shows the same.
        const float away = render::length(c.now.position - c.now.box);
        const auto roll = [&](float v, u32 by) {
            u32 h = 0;
            std::memcpy(&h, &v, sizeof h);
            h = (h ^ (h >> 15)) * by, h ^= h >> 13, h *= 0xC2B2AE35u;
            return h ^ (h >> 16);
        };
        if (c.own_style < 0 || (c.own_time > 6.5f && away > 70 && shot == kLaneShot)) {
            const int was = c.own_style < 0 ? c.last_style : c.own_style;
            const u32 h = roll(c.now.position.x + c.now.position.z, 0x85EBCA6Bu);
            c.own_style = was < 0 ? int(h % u32(kStyleCount)) : (was + 1 + int(h % u32(kStyleCount - 1))) % kStyleCount;
            c.own_ride = (h >> 20) % 3 != 0;
            if (const char* e = std::getenv("GT4R_PIT_APPROACH"); e && *e) c.own_style = std::clamp(std::atoi(e), 0, kStyleCount - 1), c.own_ride = true; // (a check's)
        }
        const int style = kStyles[c.own_style];
        const bool rolling = render::dot(c.now.velocity, c.now.velocity) > 0.09f;
        if (shot == kLaneShot) shot = style;
        else if (rolling && style != kLaneShot && (c.own_ride || style == kLongShot) && c.own_shot != kArriveShot) {
            // (the long lens until one of the crew stands before the car)
            OwnView v;
            if (style != kLongShot || (own_view(c, style, std::max(c.own_pick, 0), 0, v) && behind_crew(c, v.eye, c.now.position) < 0.1f)) shot = style;
        }
    } else if (c.own_style >= 0) {
        c.last_style = c.own_style, c.own_style = -1;
    }
    // Down a long lane another view every few seconds, and at once where a wall comes between.
    const bool lane = c.stage == 1 && shot != kArriveShot && shot == c.own_shot;
    bool cut = shot != c.own_shot;
    if (!cut && c.own_pick >= 0) cut = !own_view(c, shot, c.own_pick, c.own_time, out) || (lane && ((shot == kLaneShot && c.own_time > 5) || (c.own_time > 0.5f && !aboard(shot) && !sees(out))));
    if (cut) {
        const int from = lane ? c.own_pick + 1 : 0, count = shot == kLaneShot ? 4 : 1;
        c.own_shot = shot, c.own_time = 0, c.own_pick = -1;
        for (int k = 0; k < 4 && c.own_pick < 0; ++k) {
            const int pick = count > 1 ? (from + k) % count : k;
            if (own_view(c, shot, pick, 0, out) && (aboard(shot) || sees(out))) c.own_pick = pick;
        }
        if (shot == kArriveShot) {
            // The waiting crew stands between: the first view it leaves clear while the car rolls in, or the clearest. Another
            // first one by the approach's way.
            constexpr int kMoments = 4;
            float least = 2;
            for (int k = 0; k < kArriveViews && least > 0.03f; ++k) {
                const int pick = (k + std::max(c.own_style, 0)) % kArriveViews;
                if (!own_view(c, shot, pick, 0, out) || !sees(out)) continue;
                float hidden = 0, last = 0;
                for (int t = 0; t < kMoments; ++t)
                    hidden += (last = behind_crew(c, out.eye, c.now.position + (c.now.box - c.now.position) * (float(t) / float(kMoments - 1)))) / float(kMoments);
                hidden = std::max(hidden, last); // (it stands there the longest)
                if (hidden < least) least = hidden, c.own_pick = pick;
            }
        }
        // (no such view here: from beside the car)
        if (c.own_pick < 0 && c.stage == 1 && shot != kLaneShot && shot != kArriveShot) {
            c.own_style = 0, c.own_shot = shot = kLaneShot;
            for (int k = 0; k < 4 && c.own_pick < 0; ++k)
                if (own_view(c, shot, k, 0, out) && sees(out)) c.own_pick = k;
        }
        ++c.shot.shot;
    }
    return c.own_pick >= 0 && own_view(c, shot, c.own_pick, c.own_time, out);
}

void PitScene::step_camera(Stop& c, float dt) {
    c.shot_before = c.shot, c.shot_before_on = c.shot_on;
    c.shot_on = false;
    if (cameras_.empty()) return;
    const menu::SkeletonMotion& m = cameras_[0];
    if (!c.camera_set) {
        // The sequence by the filler's side (0x3CD188); the hubs as the car stands.
        c.camera_set = true;
        const CarSizes& s = c.sizes;
        const float nx = -s.filler_axis.x, nz = -s.filler_axis.z, px = s.filler_axis.x, pz = s.filler_axis.z;
        const float most = std::max(std::max(nx, nz), std::max(px, pz));
        const int side = most == nx ? 0 : most == nz ? 1 : most == px ? 2 : 3;
        std::string name = "pitcam_tire_unknown_seq";
        if (s.known && !(s.flags & 8)) {
            if (s.flags & 4) name = "pitcam_fuel_unknown_seq";
            else if (side == 0) name = s.filler.z < 0 ? "pitcam_fuel_FR_seq" : "pitcam_fuel_RR_seq";
            else if (side == 1) name = "pitcam_fuel_R_seq";
            else if (side == 2) name = s.filler.z < 0 ? "pitcam_fuel_FL_seq" : "pitcam_fuel_RL_seq";
            else name = "pitcam_fuel_F_seq";
        }
        auto it = camera_names_.find(name);
        if (it == camera_names_.end()) it = camera_names_.find("pitcam_tire_unknown_seq");
        c.camera_sequence = it == camera_names_.end() ? -1 : it->second.sequence;
        for (int w = 0; w < 4; ++w) {
            const render::Vec3 at = c.now.body.transform_point(c.now.hub[w]) - c.now.position;
            c.hubs[w] = {render::dot(at, c.now.right), render::dot(at, c.now.up), render::dot(at, c.now.back)};
        }
    }
    if (c.camera_sequence < 0 || size_t(c.camera_sequence) >= m.sequences.size()) return;
    const auto& q = m.sequences[size_t(c.camera_sequence)];
    if (c.stage == 1 && c.now.kind == 3) c.stopping = true;
    bool cut = false;
    c.camera_number = camera_number(c, cut);
    if (c.camera_number < 0) {
        c.camera_time = 0, c.camera_entry = -1, c.camera_clip = -1, c.camera_clock = 0;
        c.own_shot = -1, c.own_time = 0;
        c.stopping = false;
        return;
    }
    c.camera_clock += dt;
    if (cut) c.camera_time = q.start_of(c.camera_number);
    else c.camera_time = q.advance(c.camera_time, dt, c.camera_number);
    const auto* e = q.at(c.camera_time);
    if (!e || e->clips.empty()) return;
    if (c.camera_entry != e->start) {
        // An entry begun: one of its clips at random (the first only when it is alone), the car's place kept for the clips about it.
        c.camera_entry = e->start;
        const int n = int(e->clips.size());
        c.camera_pick = n >= 2 ? int(random(0, 1) * float(n - 1)) % (n - 1) + 1 : 0;
        // (ours: the next one that sees the car, or the one that sees the most of it)
        c.camera_hidden = false;
        if (blocked_ && c.camera_number >= 8) {
            float best = 2;
            const int first = c.camera_pick;
            for (int k = 0; k < std::max(n - 1, 1) && best > 0; ++k) {
                const int pick = n >= 2 ? (first - 1 + k) % (n - 1) + 1 : 0;
                if (const float h = hidden_share(c, *e, pick); h < best) best = h, c.camera_pick = pick;
            }
            c.camera_hidden = best > 0.5f;
        }
        const int clip = e->clips[size_t(c.camera_pick)];
        if (clip != c.camera_clip) {
            c.camera_clip = clip;
            c.cut_yaw = std::atan2(c.now.back.x, c.now.back.z);
            c.cut_at = c.now.position;
            ++c.shot.shot;
        }
    }
    const auto pose = m.pose(c.camera_sequence, c.camera_time, float(c.camera_pick));
    menu::SkeletonMotion::Camera cam;
    render::Vec3 eye, target, up;
    if (!m.camera(pose, cam)) return;
    int eye_in = int(m.named("CameraCoord", pose, 0) + 0.5f), target_in = int(m.named("TargetCoord", pose, 0) + 0.5f);
    if (!camera_point(c, eye_in, cam.eye, false, eye) || !camera_point(c, target_in, cam.target, false, target) || !camera_point(c, eye_in, cam.up, true, up)) return;
    // Ours, in our pits: the planned views in the disc's place, where one of them sees the car.
    OwnView own;
    const bool planned = own_camera(c, dt, own);
    if (planned) eye = own.eye, target = own.target, up = {0, 1, 0}, cam.angle = own.angle;
    else if (c.camera_hidden) return;
    if (c.camera_clock < 1) return; // (the race's own view for the first second: 0x3CBCB0)
    if (!c.shot_before_on) // (the camera taken up: 0x37DBF8)
        for (int a = 0; a < 2; ++a) c.shake[a] = c.shake_to[a] = 0;
    // The shake (0x37DC78): held by hand from the box on (0x3D2928); on the lane by the car's speed, from 10 to 80 km/h (their
    // squares, metres per second), and only while the camera itself moves.
    const bool held = c.camera_number >= 8;
    constexpr float kSlow = 7.71604919f, kFast = 493.827118f;
    const float rate = held ? 0.1f : std::clamp(render::dot(c.now.velocity, c.now.velocity) - kSlow, 0.0f, kFast) / kFast;
    const float often = held ? 0.15f : 0.3f;
    for (int a = 0; a < 2; ++a) {
        if (random(0, 1) < often) c.shake_to[a] = random(-1, 1);
        c.shake[a] += (c.shake_to[a] - c.shake[a]) * rate * 0.4f;
    }
    const bool moves = render::length(eye - c.eye) > 0.5f * dt;
    c.eye = eye;
    const float by = (held ? 1.4f : moves ? 0.7f : 0.0f) * cam.angle / 80;
    c.shot.eye = eye;
    c.shot.view = render::rotate_x(std::clamp(c.shake[0], -1.0f, 1.0f) * by) * render::rotate_y(std::clamp(c.shake[1], -1.0f, 1.0f) * by) * render::look_at(eye, target, up);
    c.shot.angle = cam.angle;
    c.shot_on = true;
}

// The view down the rest of the lane (0x3D28A0): at stage 5, the pit's camera gone, of a car that came in along the lane (one
// that starts in its box has none); picked as it begins (0x377A28, the places 0x6211A0).
void PitScene::step_leaving(Stop& c) {
    if (c.stage == 1) c.came_in = true;
    if (c.stage == 0) c.came_in = false;
    if (c.stage != 5 || !c.came_in || c.shot_on) {
        c.leaving_view = -1;
        return;
    }
    static constexpr int kPlaces[5] = {0, 21, 22, 23, 24};
    if (c.leaving_view < 0) c.leaving_view = kPlaces[std::clamp(int(random(0, 1) * 5), 0, 4)];
}

bool PitScene::camera(size_t car, CameraShot& out, bool before) const {
    if (car >= cars_.size()) return false;
    const Stop& c = cars_[car];
    out = before ? c.shot_before : c.shot;
    return before ? c.shot_before_on : c.shot_on;
}

// The frame a wheel stands in (0x3D1488, 0x3D2C48): `which` 0 the wheel that was on the car, 1 the new one.
bool PitScene::wheel_frame(const Stop& c, int k, int which, Mat4& out) const {
    const Man& m = c.men[size_t(k)];
    const int s = c.stage;
    bool hub_only = false;
    if (m.idle) {
        if (which != 1 || s != 3) return false;
        hub_only = true;
    } else if (s <= 0 || (which == 0 ? s < 3 : s >= 4)) {
        return false;
    }
    const auto yaw = [](const Mat4& b) { return std::atan2(b.m[8], b.m[10]); };
    const Mat4& body = c.now.body;
    const render::Vec3 hub = c.now.hub[k];
    Mat4 at;
    if ((which == 0 && s < 4) || (which == 1 && s >= 3)) {
        // At the hub of the car as it stands: its own turn for the wheel that was on it, the box's for the new one.
        Mat4 f = body;
        if (which == 1) f = render::translate({body.m[12], body.m[13], body.m[14]}) * render::rotate_y(c.heading - yaw(body)) *
                            render::translate({-body.m[12], -body.m[13], -body.m[14]}) * body;
        at = f * render::translate({hub.x, hub.y - kHub, hub.z});
    } else if (which == 1 && s == 2) {
        at = render::translate({body.m[12], c.place.y, body.m[14]}) * render::rotate_y(c.heading) * render::translate({hub.x, 0, hub.z});
    } else if (which == 0) {
        const render::Vec3 h = c.parted_hub[k];
        at = c.parted * render::translate({h.x, h.y - kHub, h.z});
    } else {
        at = render::translate(c.from + (c.place - c.from) * eased(c.step_in)) * render::rotate_y(c.heading) * render::translate({hub.x, 0, hub.z});
    }
    const float half = c.sizes.tire_width[k / 2] * 0.5f;
    Mat4 node = render::translate({0, kHub, 0});
    if (!hub_only) {
        const auto nodes = motions_[size_t(seq_[k].object)].nodes(pose_of(c, k), Mat4::identity());
        const auto it = nodes.find(which ? "tire1" : "tire0");
        if (it == nodes.end()) return false;
        node = it->second;
        // A wheel narrower than the motion's 259 mm keeps its outer face in the man's hands.
        if (which == 1 && tire1_z_[k] != 0) node.m[14] *= ((0.258999974f - c.sizes.tire_width[k / 2]) + tire1_z_[k]) / tire1_z_[k];
    }
    out = at * render::rotate_y(k & 1 ? -kPi / 2 : kPi / 2) * render::translate({0, 0, half}) * node * render::translate({0, 0, -half}) *
          render::rotate_y(-kPi / 2);
    // The hub's turn, while the wheel is on it.
    const float turn = hub_only ? 1.0f : which ? c.turn_in[k] : c.turn_out[k];
    if (turn > 0) out = out * render::rotate_y(-c.now.steer[k] * turn);
    const float spin = hub_only ? c.now.spin[k] : c.spin[k];
    out = out * render::rotate_x(k & 1 ? spin : -spin);
    return true;
}

// The air hoses from the pit's stand to the wheel guns (0x3CA698, 0x3CAAC8, 0x3CA168): along the ground between, two crossed
// ribbons 2 cm wide, black, four fifths opaque.
void PitScene::add_hoses(std::vector<render::DrawItem>& items, const Stop& c, const std::array<render::Vec3, 4>& guns, const std::array<bool, 4>& with) {
    if (!ctx_) return;
    static constexpr float kTops[4] = {-1.5f, 1.5f, -1.375f, 1.375f};
    constexpr float kHeight = 2.125f, kSway = 6.23999977f;
    constexpr int kSamples = 24;
    const Mat4 stand = render::translate(c.now.gantry) * render::rotate_y(c.now.gantry_heading);
    scene::Mesh mesh;
    mesh.name = "hoses";
    const auto curve = [](const std::array<float, 4>& p, bool height) {
        menu::SkeletonMotion::Channel ch;
        ch.start = 0, ch.first = p[0];
        if (height) ch.pieces = {{p[1], p[0] * 0.1f + p[1] * 0.9f, 0.4f, p[1]}, {p[1] * 0.667f + p[2] * 0.333f, p[1] * 0.334f + p[2] * 0.666f, 0.6f, p[2]}, {p[2] * 0.9f + p[3] * 0.1f, p[2], 1, p[3]}};
        else ch.pieces = {{p[0], p[0] * 0.5f + p[1] * 0.5f, 0.4f, p[1]}, {p[1] * 0.667f + p[2] * 0.333f, p[1] * 0.334f + p[2] * 0.666f, 0.6f, p[2]}, {p[2] * 0.5f + p[3] * 0.5f, p[3], 1, p[3]}};
        return ch;
    };
    for (int k = 0; k < 4; ++k) {
        if (!with[size_t(k)]) continue;
        const render::Vec3 p0 = stand.transform_point(c.now.booms ? render::Vec3{k % 2 ? 1.5f : -1.5f, kHeight, k < 2 ? -kGantryBoom : kGantryBoom} : render::Vec3{kTops[k], kHeight, 0}), p3 = guns[size_t(k)];
        const float ground = c.now.box.y + 0.02f;
        render::Vec3 p1{p0.x * 0.6f + p3.x * 0.4f, ground, p0.z * 0.6f + p3.z * 0.4f}, p2{p0.x * 0.4f + p3.x * 0.6f, ground, p0.z * 0.4f + p3.z * 0.6f};
        float a = c.sway[k].x * kSway, b = c.sway[k].z * kSway;
        const float dx = p3.x - p0.x, dz = p3.z - p0.z, l2 = dx * dx + dz * dz;
        if ((a != 0 || b != 0) && l2 >= 9.99999902e-05f) {
            const float by = 1 / std::sqrt(l2), ux = dx * by, uz = dz * by;
            if (l2 < 0.00249999948f) {
                const float less = (l2 - 9.99999902e-05f) / 0.00239999942f;
                a *= less, b *= less;
            }
            const float ox = uz * a + ux * b, oz = -ux * a + uz * b;
            p1.x += ox, p1.z += oz, p2.x += ox * 0.5f, p2.z += oz * 0.5f;
        }
        const auto cx = curve({p0.x, p1.x, p2.x, p3.x}, false), cy = curve({p0.y, p1.y, p2.y, p3.y}, true), cz = curve({p0.z, p1.z, p2.z, p3.z}, false);
        std::array<render::Vec3, kSamples> line;
        for (int i = 0; i < kSamples; ++i) {
            const float t = i == kSamples - 1 ? 1.0f : float(i) * 0.043478258f;
            line[size_t(i)] = {cx.at(t), cy.at(t), cz.at(t)};
        }
        render::Vec3 side{1, 0, 0}, other{0, 0, -1};
        const u32 first = u32(mesh.vertices.size());
        const auto push = [&](const render::Vec3& p) {
            scene::Vertex v;
            v.pos[0] = p.x, v.pos[1] = p.y, v.pos[2] = p.z;
            v.normal[1] = 1;
            v.color = 0xCC000000u; // (alpha 0.8)
            mesh.vertices.push_back(v);
        };
        for (int i = 0; i < kSamples; ++i) {
            if (i + 1 < kSamples) {
                render::Vec3 d = line[size_t(i + 1)] - line[size_t(i)];
                if (const float l = render::length(d); l > 0) {
                    d = d * (1 / l);
                    if (d.x != 0) side = {-d.y, d.x, 0};
                    else if (d.y != 0) side = {0, -d.z, d.y};
                    else side = {side.x, 0, -d.x};
                    side = render::normalize(side);
                    other = render::cross(d, side);
                }
            }
            const render::Vec3 p = line[size_t(i)];
            push(p + side * 0.01f), push(p - side * 0.01f), push(p + other * 0.01f), push(p - other * 0.01f);
        }
        for (u32 i = 0; i + 1 < u32(kSamples); ++i)
            for (u32 r = 0; r < 2; ++r) {
                const u32 v = first + 4 * i + 2 * r;
                for (const u32 x : {v, v + 1, v + 4, v + 1, v + 5, v + 4}) mesh.indices.push_back(x);
            }
    }
    if (mesh.indices.empty()) return;
    scene::Primitive prim;
    prim.index_count = u32(mesh.indices.size());
    prim.flags = scene::kAlphaBlend | scene::kDoubleSided | scene::kUnlit;
    mesh.primitives.push_back(prim);
    if (!hose_model_) {
        scene::Model m;
        m.name = "pit hoses";
        m.meshes.push_back(mesh);
        hose_model_ = std::make_unique<render::GpuModel>(*ctx_, m);
        hose_lines_ = std::make_unique<render::GpuModel>(*ctx_, *hose_model_);
    }
    std::vector<scene::Mesh> meshes{std::move(mesh)};
    if (hose_lines_->update_geometry(meshes)) items.push_back({hose_lines_.get(), Mat4::identity(), 0});
}

void PitScene::add_items(std::vector<render::DrawItem>& items, std::vector<Wheel>& wheels, size_t car) {
    if (!active(car)) return;
    Stop& c = cars_[car];
    const float in = eased(c.step_in);
    const Mat4 root = render::translate(c.from + (c.place - c.from) * in) * render::rotate_y(c.heading);
    const int outfit = suits_.empty() ? 0 : std::max(outfits_[car], 0) + (light_kit_ ? kCrewOutfits : 0);
    const std::vector<std::unique_ptr<render::GpuModel>>* dress = outfit ? &dressed(outfit) : nullptr;
    std::array<render::Vec3, 4> guns;
    std::array<bool, 4> with{};
    for (int k = 0; k < kMen; ++k) {
        const Man& m = c.men[size_t(k)];
        if (number(c, k) < 0 || m.idle) continue;
        const Mat4 at = root * render::translate(m.from + (m.pos - m.from) * in) * render::rotate_y(m.heading) * render::scale({kScale, kScale, kScale});
        const auto nodes = motions_[size_t(seq_[k].object)].nodes(pose_of(c, k), Mat4::identity());
        if (const auto it = nodes.find("gun"); k < 4 && it != nodes.end()) {
            const Mat4 g = at * it->second;
            guns[size_t(k)] = {g.m[12], g.m[13], g.m[14]}, with[size_t(k)] = true;
        }
        // The models named for a node are drawn at it (the helmet, the wheel gun, the nozzle, the sign), the men by their bones.
        const auto figure = [&](const Mat4& to, const std::vector<mdls::Symbol>& symbols, const std::vector<mdls::Bone>& bones, const FigureSkin& skin, int skinned,
                                const std::vector<std::unique_ptr<render::GpuModel>>& models, std::array<PosedFigure, kMen>& posed,
                                const std::vector<std::unique_ptr<render::GpuModel>>* in) {
            const auto worn = [&](size_t i) { return in && i < in->size() && (*in)[i] ? (*in)[i].get() : models[i].get(); };
            for (const mdls::Symbol& s : symbols) {
                const auto it = nodes.find(s.name);
                if (it == nodes.end() || s.value >= models.size() || !models[s.value]) continue;
                items.push_back({worn(s.value), to * it->second, 0});
            }
            if (skinned < 0 || size_t(skinned) >= models.size() || !models[size_t(skinned)]) return;
            const render::GpuModel* g = posed[size_t(k)].pose(*ctx_, *worn(size_t(skinned)), skin, menu::palette(bones, nodes));
            if (g) items.push_back({g, to, 0});
        };
        if (shadows_ && shadow_skinned_ >= 0) {
            // The shadow's figure thrown flat along the light, at most 1.5 m a metre (0x3D1BE0).
            float sx = at.m[0] * shear_.x + at.m[2] * shear_.z, sz = at.m[8] * shear_.x + at.m[10] * shear_.z;
            if (const float l2 = sx * sx + sz * sz; l2 >= 2.25f) {
                const float by = 1.5f / std::sqrt(l2);
                sx *= by, sz *= by;
            }
            Mat4 flat;
            flat.m = {1, 0, 0, 0, sx, 0, sz, 0, 0, 0, 1, 0, 0, 0.01f, 0, 1};
            figure(at * flat, shadow_symbols_, shadow_bones_, shadow_skin_, shadow_skinned_, shadow_models_, shadow_posed_, nullptr);
        }
        figure(at, symbols_, bones_, outfit >= kCrewOutfits ? light_skin_ : skin_, skinned_, models_, posed_[size_t(outfit)], dress);
    }
    add_hoses(items, c, guns, with);
    for (int k = 0; k < 4; ++k)
        for (int which = 0; which < 2; ++which) {
            Wheel w;
            w.wheel = k, w.fresh = which == 1;
            if (wheel_frame(c, k, which, w.frame)) wheels.push_back(w);
        }
}

} // namespace gt4r::race
