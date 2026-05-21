
# midi_to_c_song.py
# pip install mido

import mido

PITCH_REST = 255

def add_repeated_note_gaps(events, gap_ticks=12, only_repeated=True):
    """
    Insert short REST notes to create separation (re-attack) between notes.
    events: list of (pitch, vel, dur) in OUTPUT tick units already.
    gap_ticks: rest length to insert
    only_repeated: if True, only insert gap when next pitch is the same
    """
    out = []
    n = len(events)
    for i, (p, v, d) in enumerate(events):
        # keep rests as-is
        if p == PITCH_REST or v == 0 or d <= 0:
            out.append((p, v, d))
            continue

        next_pitch = events[i+1][0] if i + 1 < n else None
        need_gap = (not only_repeated) or (next_pitch == p)

        if need_gap and d > gap_ticks:
            out.append((p, v, d - gap_ticks))
            out.append((PITCH_REST, 0, gap_ticks))
        else:
            out.append((p, v, d))
    return out

def midi_to_c(mid_path, track_index=0, name="SONG_MB",
              ticks_per_beat_out=480, default_vel=80):
    mid = mido.MidiFile(mid_path)
    tpb_in = mid.ticks_per_beat

    # grab tempo if present
    tempo = mido.bpm2tempo(146)  # default around the sheet marking
    for tr in mid.tracks:
        for msg in tr:
            if msg.type == "set_tempo":
                tempo = msg.tempo
                break

    def scale(dt):
        return int(round(dt * (ticks_per_beat_out / tpb_in)))

    tr = mid.tracks[track_index]
    cur = 0
    active = {}  # note -> (start_tick, vel)
    intervals = []

    for msg in tr:
        cur += msg.time
        if msg.type == "note_on" and msg.velocity > 0:
            active[msg.note] = (cur, msg.velocity)
        elif msg.type == "note_off" or (msg.type == "note_on" and msg.velocity == 0):
            if msg.note in active:
                s, v = active.pop(msg.note)
                intervals.append((s, cur, msg.note, v))

    intervals.sort(key=lambda x: (x[0], x[2]))

    events = []
    t = 0
    i = 0
    while i < len(intervals):
        s, e, p, v = intervals[i]

        # rest gap
        if s > t:
            events.append((PITCH_REST, 0, scale(s - t)))
            t = s

        # if multiple notes start same time, pick highest pitch (simple monophonic reduction)
        same = [intervals[i]]
        j = i + 1
        while j < len(intervals) and intervals[j][0] == s:
            same.append(intervals[j])
            j += 1
        s2, e2, p2, v2 = max(same, key=lambda x: x[2])

        events.append((p2, v2 or default_vel, scale(e2 - s2)))
        t = e2
        i = j

    events = add_repeated_note_gaps(events, gap_ticks=12, only_repeated=True)
    arr = f"{name}_NOTES"
    out = []
    out.append(f"static const Note {arr}[] = {{")
    for pitch, vel, dur in events:
        out.append(f"  {{{pitch}, {vel}, {dur}}},")
    out.append("};\n")
    out.append(f"const Song {name} = {{")
    out.append(f"  .notes = {arr},")
    out.append(f"  .length = sizeof({arr})/sizeof({arr}[0]),")
    out.append(f"  .tempo_bpm = {round(mido.tempo2bpm(tempo))},")
    out.append(f"  .ticks_per_beat = {ticks_per_beat_out},")
    out.append("};")
    return "\n".join(out)

if __name__ == "__main__":
    c_text = midi_to_c("mr_brightside.mid", track_index=0, name="brightside")

    out_path = "brightside.c"
    with open(out_path, "w", newline="\n") as f:
        f.write(c_text)
        f.write("\n")

    print(f"Wrote {out_path}")