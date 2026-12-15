#!/usr/bin/env python3
# Copyright (C) 2026 LexLongcoding
# SPDX-License-Identifier: AGPL-3.0-or-later
"""
Builds docs/DarkSkies-User-Manual.pdf.

Control ranges and defaults are read straight from Source/Parameters.h, voice presets from
Source/VoicePresets.h and kits from Source/FactoryPatches.h, so the manual stays in step with the plugin.
Requires: pip install reportlab.   Run from anywhere:  python3 docs/manual/make_manual.py
"""
import os, re
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_CENTER
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Table, TableStyle, Image,
                                PageBreak, KeepTogether, NextPageTemplate, CondPageBreak)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "docs", "DarkSkies-User-Manual.pdf")
IMG = os.path.join(ROOT, "docs", "images")
VERSION = re.search(r"project\(\$\{PRODUCT_TARGET\} VERSION ([0-9.]+)\)", open(os.path.join(ROOT, "CMakeLists.txt")).read()).group(1)

FONTS = os.path.join(ROOT, "Resources", "Fonts")
pdfmetrics.registerFont(TTFont("Disp", os.path.join(FONTS, "DecuDisplay-Bold.ttf")))
pdfmetrics.registerFont(TTFont("DispBlack", os.path.join(FONTS, "DecuDisplay-Black.ttf")))
pdfmetrics.registerFont(TTFont("Mono", os.path.join(FONTS, "ShareTechMono-Regular.ttf")))

BLACK  = colors.HexColor("#060709")
SLATE  = colors.HexColor("#16181D")
SLATE2 = colors.HexColor("#2B2F38")
PURPLE = colors.HexColor("#8A3CFF")
ORCHID = colors.HexColor("#CF5BFF")
LAV    = colors.HexColor("#B994FF")
AMBER  = colors.HexColor("#FFA040")
INK    = colors.HexColor("#15161B")
SOFT   = colors.HexColor("#F3F1F8")
RULE   = colors.HexColor("#DCD6EA")
MUTED  = colors.HexColor("#5F6170")

S = {
    "h1":   ParagraphStyle("h1", fontName="Disp", fontSize=20, leading=24, textColor=INK, spaceBefore=4, spaceAfter=10),
    "h2":   ParagraphStyle("h2", fontName="Disp", fontSize=13, leading=17, textColor=PURPLE, spaceBefore=12, spaceAfter=5),
    "h3":   ParagraphStyle("h3", fontName="Helvetica-Bold", fontSize=10.5, leading=14, textColor=INK, spaceBefore=8, spaceAfter=3),
    "body": ParagraphStyle("body", fontName="Helvetica", fontSize=9.6, leading=13.6, textColor=INK, spaceAfter=6),
    "bul":  ParagraphStyle("bul", fontName="Helvetica", fontSize=9.6, leading=13.4, textColor=INK, leftIndent=14, bulletIndent=3, spaceAfter=2.5),
    "cell": ParagraphStyle("cell", fontName="Helvetica", fontSize=8.6, leading=11, textColor=INK),
    "cellb":ParagraphStyle("cellb", fontName="Helvetica-Bold", fontSize=8.6, leading=11, textColor=INK),
    "head": ParagraphStyle("head", fontName="Mono", fontSize=8.6, leading=11, textColor=colors.white),
    "cap":  ParagraphStyle("cap", fontName="Helvetica-Oblique", fontSize=8.4, leading=11, textColor=MUTED, alignment=TA_CENTER, spaceBefore=3, spaceAfter=10),
    "note": ParagraphStyle("note", fontName="Helvetica", fontSize=9, leading=12.6, textColor=INK),
    "toc":  ParagraphStyle("toc", fontName="Helvetica", fontSize=10.5, leading=18, textColor=INK),
}

def P(t, s="body"): return Paragraph(t, S[s])
def bullets(items): return [Paragraph(i, S["bul"], bulletText="•") for i in items]
def mono(t): return f"<font face='Mono'>{t}</font>"

def note(text, colour=PURPLE):
    t = Table([[Paragraph(text, S["note"])]], colWidths=[6.5 * inch])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), SOFT), ("LINEBEFORE", (0, 0), (0, -1), 3, colour),
                           ("LEFTPADDING", (0, 0), (-1, -1), 10), ("RIGHTPADDING", (0, 0), (-1, -1), 10),
                           ("TOPPADDING", (0, 0), (-1, -1), 7), ("BOTTOMPADDING", (0, 0), (-1, -1), 7)]))
    return t

def table(rows, widths, header=True, accent=SLATE):
    data = [[c if not isinstance(c, str) else Paragraph(c, S["head" if (header and r == 0) else "cell"]) for c in row]
            for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    st = [("VALIGN", (0, 0), (-1, -1), "TOP"), ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
          ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
          ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5)]
    if header: st += [("BACKGROUND", (0, 0), (-1, 0), accent), ("LINEBELOW", (0, 0), (-1, 0), 2, PURPLE)]
    for r in range(1 if header else 0, len(rows)):
        if r % 2 == 0: st.append(("BACKGROUND", (0, r), (-1, r), SOFT))
    t.setStyle(TableStyle(st))
    return t

def shot(name, width=6.5 * inch, caption=None):
    path = os.path.join(IMG, name)
    from reportlab.lib.utils import ImageReader
    iw, ih = ImageReader(path).getSize()
    out = [Image(path, width=width, height=width * ih / iw)]
    if caption: out.append(P(caption, "cap"))
    return KeepTogether(out)

# ---------------------------------------------------------------- data from source
SPEC_RE = re.compile(r'\{\s*"(\w+)",\s*"([^"]+)",\s*"([^"]+)",\s*([-0-9.]+)f,\s*([-0-9.]+)f,\s*([-0-9.]+)f,\s*([-0-9.]+)f,\s*U::(\w+)\s*\}')
SPECS = {m[0]: dict(id=m[0], name=m[1], knob=m[2], lo=float(m[3]), hi=float(m[4]), default=float(m[6]), unit=m[7])
         for m in SPEC_RE.findall(open(os.path.join(ROOT, "Source", "Parameters.h")).read())}
ALGOS = ["PAIRS", "TWIN STACK", "CROSS RING", "BELL TREE", "SWARM", "GONG"]

def fmt(v, unit):
    if unit == "Percent":   return f"{round(v * 100)}%"
    if unit == "Width":     return "MONO" if v < 0.005 else f"{round(v * 100)}%"
    if unit == "Bipolar":   return f"{'+' if v > 0 else ''}{round(v * 100)}%"
    if unit == "Hz":        return f"{v:.1f} Hz" if v < 20 else f"{round(v)} Hz"
    if unit == "Time":      return f"{round(v * 1000)} ms" if v < 1 else f"{v:.2f} s".replace(".00 s", " s")
    if unit == "Semitones": return f"{'+' if v > 0 else ''}{v:g} st"
    if unit == "Ratio":     return f"{v:.2f}:1"
    if unit == "Decibels":  return f"{v:g} dB"
    if unit == "Milliseconds": return f"{v:g} ms"
    if unit == "Algorithm": return f"{round(v)} {ALGOS[round(v) - 1]}"
    if unit == "Toggle":    return "ON" if v >= 0.5 else "OFF"
    return f"{v:g}"

def rng(s):
    if s["unit"] == "Toggle": return "OFF / ON"
    return f"{fmt(s['lo'], s['unit'])} to {fmt(s['hi'], s['unit'])}"

COMMON = {"tune": "Tuning of the voice.", "decay": "How long it rings (time to fade by 60 dB).",
          "level": "Volume of this voice.", "send": "How much goes to the ROOM (dark ambience on the bus)."}

def controls(prefix, desc, accent=SLATE):
    d = dict(COMMON); d.update(desc)
    rows = [["CONTROL", "WHAT IT DOES", "RANGE", "DEFAULT"]]
    for pid, s in SPECS.items():
        if pid.split("_")[0] != prefix: continue
        rows.append([f"<b>{s['knob']}</b>", d.get(pid.split("_", 1)[1], ""), rng(s), fmt(s["default"], s["unit"])])
    return table(rows, [0.9 * inch, 3.5 * inch, 1.35 * inch, 0.75 * inch], accent=accent)

PRESETS = re.findall(r'\{ C::(\w+), "([^"]+)"', open(os.path.join(ROOT, "Source", "VoicePresets.h")).read())
_FP = open(os.path.join(ROOT, "Source", "FactoryPatches.h")).read()
KIT_ROWS = re.findall(r'\{ "([A-Z0-9 ]+)", Bus::(\w+),\s*\{ ([^}]*)\}', _FP)
KITS = ["INIT"] + [k[0] for k in KIT_ROWS]

# ---------------------------------------------------------------- page decoration
def on_cover(c, doc):
    w, h = letter
    c.setFillColor(BLACK); c.rect(0, 0, w, h, stroke=0, fill=1)
    for i in range(14, 0, -1):   # purple aura
        c.setFillColor(colors.Color(0.54, 0.24, 1.0, alpha=0.012)); c.circle(w * 0.85, 1.2 * inch, i * 0.4 * inch, stroke=0, fill=1)
    c.setFillColor(colors.Color(0.54, 0.24, 1.0, alpha=0.25)); c.rect(0.75 * inch, h - 3.07 * inch, w - 1.5 * inch, 6, stroke=0, fill=1)
    c.setFillColor(PURPLE); c.rect(0.75 * inch, h - 3.05 * inch, w - 1.5 * inch, 2, stroke=0, fill=1)
    c.setFont("DispBlack", 54)
    for i, a in ((4, 0.08), (2, 0.15)):
        c.setFillColor(colors.Color(0.54, 0.24, 1.0, alpha=a)); c.drawString(0.75 * inch - i * 0.5, h - 2.2 * inch - i * 0.5, "DARK SKIES")
    c.setFillColor(colors.HexColor("#DCDDE6")); c.drawString(0.75 * inch, h - 2.2 * inch, "DARK SKIES")
    c.setFillColor(LAV); c.setFont("Mono", 13); c.drawString(0.78 * inch, h - 2.65 * inch, "DIGITAL DRUM SYNTHESIZER")
    c.setFont("Disp", 26); c.setFillColor(colors.white); c.drawString(0.75 * inch, h - 3.75 * inch, "USER MANUAL")
    c.setFont("Mono", 11); c.setFillColor(LAV)
    c.drawString(0.78 * inch, h - 4.1 * inch, f"VERSION {VERSION}  //  VST3 + STANDALONE  //  WINDOWS + LINUX")
    iw = w - 1.5 * inch; ih = iw * 900 / 1440
    c.drawImage(os.path.join(IMG, "view_rack.png"), 0.75 * inch, 1.35 * inch, iw, ih)
    c.setStrokeColor(SLATE2); c.setLineWidth(1); c.rect(0.75 * inch, 1.35 * inch, iw, ih)
    c.setFont("Mono", 9); c.setFillColor(colors.HexColor("#737886"))
    c.drawString(0.78 * inch, 0.8 * inch, "FREE & OPEN SOURCE  //  GNU AGPL v3.0 OR LATER  //  GITHUB.COM/LEXLONGCODING/DARKSKIES")

def on_page(c, doc):
    w, h = letter
    c.setFillColor(BLACK); c.rect(0, h - 0.42 * inch, w, 0.42 * inch, stroke=0, fill=1)
    c.setFont("DispBlack", 11); c.setFillColor(colors.HexColor("#DCDDE6")); c.drawString(0.75 * inch, h - 0.28 * inch, "DARK SKIES")
    c.setFont("Mono", 8.5); c.setFillColor(LAV); c.drawRightString(w - 0.75 * inch, h - 0.28 * inch, "USER MANUAL  //  v" + VERSION)
    c.setFillColor(PURPLE); c.rect(0, h - 0.44 * inch, w, 2, stroke=0, fill=1)
    c.setFont("Mono", 8.5); c.setFillColor(MUTED); c.drawCentredString(w / 2, 0.45 * inch, str(doc.page))

# ---------------------------------------------------------------- content
story = [NextPageTemplate("body"), PageBreak(), P("Contents", "h1")]
toc = ["1  Welcome", "2  Installing", "3  Quick start", "4  The pads (General MIDI)", "5  The editor",
       "6  Pads, keyboards and MIDI learn", "7  The voices", "8  The drum bus and the 12AX7", "9  Multi-out",
       "10  The sequencer (SEQ VIEW)", "11  Kits and voice presets", "12  Sound design tips", "13  Troubleshooting",
       "14  Credits and license"]
story += [P(t, "toc") for t in toc]
story += [Spacer(1, 14), note("<b>New to plug-ins?</b> Read sections 2 and 3 first - they get you from download to "
                              "hitting pads in a few minutes. Everything else is reference you can dip into."), PageBreak()]

# 1
story += [P("1  Welcome", "h1"),
          P("Dark Skies is a drum synthesizer for modern dark techno. Every sound is synthesized in real time - no "
            "samples - and it is voiced for weight, clarity, depth and metallic character: enormous but controlled "
            "kicks, dense tonal snares, shimmering FM cymbals and synthetic toms. It is meant to sound finished "
            "before you touch an advanced control, and to stay focused rather than become a modular lab."),
          P("What's inside", "h2")]
story += bullets([
    "<b>16 voices on 16 pads</b>, laid out on the General MIDI drum map like Cubase's drum pads (pad 1 = C1 / 36).",
    "<b>Four specialised engines</b> for the core instruments: hybrid <b>kick</b> (Kick 1, Kick 2), dual-resonator "
    "<b>snare</b> (Snare 1, Snare 2), six-operator <b>FM cymbal</b> (closed hat, open hat, ride, crash) and tuned "
    "<b>tom</b> resonator (Lo Tom, Hi Tom).",
    "<b>Six percussion and FX voices</b>: Rim, Clap, Shaker, Bell, Zap and Phantom.",
    "<b>Real polyphony</b>: every instrument has several voices, so hits overlap and cymbal tails ring out naturally.",
    "<b>Drum bus</b>: a glowing <b>12AX7 tube</b>, transient shaper, bus compressor, a short dark room with per-voice "
    "sends, stereo width that keeps the lows mono, and output protection.",
    "<b>Step sequencer</b> with 16 patterns; every voice has its own length up to 32 steps, so lines can run "
    "against each other in polyrhythms. Roll, shift, probability, swing, song mode.",
    "<b>Multi-out</b>: a stereo output per pad besides the main output.",
    f"<b>Four views</b> (RACK, PAD, SEQ, MASTER), MIDI learn for pads and knobs, <b>{len(KITS)} kits</b> and "
    f"<b>{len(PRESETS)} voice presets</b>.",
])
story += [PageBreak()]

# 2
story += [P("2  Installing", "h1"),
          P("Dark Skies comes as a <b>VST3 plug-in</b> for your DAW (Cubase, Reaper, Bitwig, Ableton Live, FL Studio, "
            "Ardour...) and a <b>Standalone</b> app you can play without a DAW. Download the zip for your system from "
            "the GitHub release page."),
          P("Windows (64-bit)", "h2")]
story += bullets([
    f"<b>VST3:</b> copy the whole {mono('Dark Skies.vst3')} folder to {mono('C:&#92;Program Files&#92;Common Files&#92;VST3&#92;')} "
    "and rescan plug-ins in your DAW. Dark Skies appears as an instrument.",
    f"<b>Standalone:</b> double-click {mono('Dark Skies.exe')}. No installation needed.",
    "If Windows shows <i>\"Windows protected your PC\"</i> (the app isn't signed with a paid certificate), click "
    "<b>More info</b>, then <b>Run anyway</b>.",
])
story += [P("Linux (x86_64)", "h2")]
story += bullets([
    f"<b>VST3:</b> copy {mono('Dark Skies.vst3')} to {mono('~/.vst3/')} and rescan in your DAW.",
    f"<b>Standalone:</b> run {mono('./&quot;Dark Skies&quot;')}. It supports ALSA and JACK (with PipeWire, "
    f"{mono('pw-jack')} works too).",
])
story += [P("Setting up the Standalone", "h2"), P("Click <b>Options</b>, then <b>Audio/MIDI Settings...</b>")]
story += bullets(["<b>Output:</b> choose your audio interface; a buffer of 128-256 samples is a good start.",
                  "<b>MIDI input:</b> tick your pad controller or keyboard under <i>Active MIDI inputs</i>."])
story += [Spacer(1, 6), note("<b>Building it yourself:</b> Dark Skies is open source. The README explains how to build "
                             "it, or how to let GitHub build the Windows and Linux versions for you."), PageBreak()]

# 3
story += [P("3  Quick start", "h1")]
story += bullets([
    "<b>1. Load it.</b> Put Dark Skies on an instrument track, or open the Standalone.",
    "<b>2. Hear it.</b> Click any pad in the window.",
    "<b>3. Play it.</b> Dark Skies listens on the General MIDI drum map out of the box: a pad controller on its "
    "default bank (36-51), your DAW's drum editor (Cubase drum maps included) and GM drum MIDI files all play the "
    "right sounds.",
    "<b>4. Shape a sound.</b> In PAD VIEW, click a pad: its controls appear large on the right. Or open a voice's "
    "<b>VOICE PRESETS</b>.",
    "<b>5. Try kits.</b> The arrows either side of the LCD step through the factory kits.",
    "<b>6. Program a beat.</b> In SEQ VIEW, click cells, press <b>PLAY</b> (or play your DAW).",
    "<b>7. Glue it.</b> In MASTER, push the tube's DRIVE a little - and watch it glow.",
])
story += [PageBreak()]

# 4 pads
story += [P("4  The pads (General MIDI)", "h1"),
          P("Pad 1 is note 36 (C1) at the bottom-left; the notes count up chromatically to pad 16 = 51 (D#2) at the "
            "top-right - the same arrangement as Cubase's drum pads. Every sound sits on the note whose General MIDI "
            "role matches it. The five sounds GM has no slot for in 36-51 take the notes GM gives to extra toms and "
            "the pedal hat (43, 44, 45, 47, 50)."),
          P("Note names use middle C = C3 (Cubase / Akai / Ableton convention).", "cap")]
grid = [["Hi Tom<br/>48 C2", "Crash<br/>49 C#2", "Zap<br/>50 D2", "Ride<br/>51 D#2"],
        ["Shaker<br/>44 G#1", "Phantom<br/>45 A1", "Open Hat<br/>46 A#1", "Bell<br/>47 B1"],
        ["Snare 2<br/>40 E1", "Lo Tom<br/>41 F1", "Closed Hat<br/>42 F#1", "Kick 2<br/>43 G1"],
        ["Kick 1<br/>36 C1", "Rim<br/>37 C#1", "Snare 1<br/>38 D1", "Clap<br/>39 D#1"]]
core = {"Hi Tom", "Crash", "Ride", "Open Hat", "Snare 2", "Lo Tom", "Closed Hat", "Kick 2", "Kick 1", "Snare 1"}
gt = Table([[Paragraph(c, ParagraphStyle("g", parent=S["cellb"], alignment=TA_CENTER, leading=13, textColor=colors.white)) for c in r] for r in grid],
           colWidths=[1.55 * inch] * 4, rowHeights=[0.62 * inch] * 4)
gs = [("GRID", (0, 0), (-1, -1), 2, colors.white), ("VALIGN", (0, 0), (-1, -1), "MIDDLE")]
for r in range(4):
    for col in range(4):
        gs.append(("BACKGROUND", (col, r), (col, r), colors.HexColor("#5B23B8") if grid[r][col].split("<br/>")[0] in core else colors.HexColor("#8A3AA8")))
gt.setStyle(TableStyle(gs))
story += [gt, P("Deep purple: core instruments. Orchid: added percussion / FX.", "cap")]
story += [P("Other General MIDI notes", "h2"),
          P("The rest of the GM drum map plays the pad that suits it best, so GM files and drum maps sound sensible:")]
story += [table([["NOTES", "PLAY", "GM NAMES"],
                 ["35", "Kick 2", "Acoustic bass drum"], ["52, 55, 57", "Crash", "Chinese, splash, crash 2"],
                 ["53, 59", "Ride", "Ride bell, ride 2"], ["54, 69, 70, 82", "Shaker", "Tambourine, cabasa, maracas, shaker"],
                 ["56, 67, 68, 80, 81", "Bell", "Cowbell, agogos, triangles"],
                 ["60, 61, 62, 63, 65", "Hi Tom", "Bongos, congas, high timbale"], ["64, 66", "Lo Tom", "Low conga, low timbale"],
                 ["75, 76, 77", "Rim", "Claves, wood blocks"], ["27, 28, 29, 30", "Zap", "High Q, slap, scratches"],
                 ["58, 71-74, 78, 79", "Phantom", "Vibraslap, whistles, guiros, cuicas"]],
                [1.6 * inch, 1.1 * inch, 3.8 * inch])]
story += [Spacer(1, 6), note("Because notes 43, 45, 47 and 50 belong to Kick 2, Phantom, Bell and Zap, a GM file's tom fill "
                             "on those notes plays those sounds. To keep GM tom fills on the toms, MIDI-learn the notes "
                             "you want onto Lo Tom / Hi Tom (section 6).", ORCHID), PageBreak()]

# 5 editor
story += [P("5  The editor", "h1"), P("The header is the same in every view:")]
story += bullets([
    "<b>RACK VIEW / PAD VIEW / SEQ VIEW / MASTER</b> - the four views (remembered with your project).",
    f"<b>LCD</b> - the current kit, e.g. {mono('PATCH 02 // WAREHOUSE 4AM')}; a {mono('*')} means it changed since "
    "loading. While you turn a knob it shows the value. Click it for the kit menu; the arrows step through kits.",
    "<b>PAD LAYOUT...</b> - which MIDI notes play which pads (section 6).",
    "<b>MIDI LEARN</b> - assign notes and controller knobs (section 6).",
])
story += [shot("view_rack.png", caption="RACK VIEW: the eight core instruments on top; toms, percussion / FX and the drum bus below."),
          P("RACK VIEW", "h2"),
          P("Every voice is a column of knobs with a trigger pad underneath: the pad shows the note that plays it, "
            "flashes with a purple LED when hit, and plays the voice when clicked. <b>Click a voice's title</b> (the "
            "small arrow) for its voice presets; the loaded preset's name appears under the title. The DRUM BUS panel "
            "holds the tube (click it to switch it), its DRIVE, the ROOM return and the output LEVEL with meters.")]
story += [CondPageBreak(4 * inch),
          shot("view_pad.png", caption="PAD VIEW: the 16 pads, the selected voice's controls, the drum bus."),
          P("PAD VIEW", "h2"),
          P("The 4x4 grid in note order. <b>Click a pad</b> to hear it and edit it: its controls appear large on the "
            "right, with <b>VOICE PRESETS</b> above them - select, shape and audition without opening anything else. "
            "Each pad shows its last velocity (VEL) and a level meter along its bottom edge.")]
story += [P("Knobs", "h2")]
story += bullets([
    "Drag up/down (or sideways). The LCD shows the value; hover for the full name.",
    "<b>Double-click</b> to reset to the default. <b>Right-click</b> to MIDI-learn, clear the controller, or reset.",
    "Each knob's abalone inlay is a different piece of shell - it turns with the value; the bright line is the pointer.",
    "Resize the window from its bottom-right corner; it keeps its shape and remembers its size.",
])
story += [PageBreak()]

# 6 midi
story += [P("6  Pads, keyboards and MIDI learn", "h1"),
          P("Each pad answers to one or more MIDI notes. The <b>PAD LAYOUT...</b> menu has presets:")]
story += [table([["PRESET", "NOTES", "USE IT FOR"],
                 ["General MIDI drum map (default)", "36-51 + GM extras", "DAW drum maps (Cubase), e-kits, GM drum files, pad controllers"],
                 ["Pads only: notes 36-51", "36 to 51", "Pad controllers, without the extra GM notes"],
                 ["Keyboard: from C2", "48 to 63", "A MIDI keyboard, lower octave"],
                 ["Keyboard: from middle C", "60 to 75", "A MIDI keyboard around middle C"]],
                [2.2 * inch, 1.4 * inch, 2.9 * inch])]
story += [P("MIDI learn", "h2")]
story += bullets([
    f"Click <b>MIDI LEARN</b>: every pad and knob is outlined with its note ({mono('N 36')}) or controller ({mono('CC 21')}).",
    "Click a <b>pad</b>, then hit a key or pad: that note now plays it (taken from any other pad that had it).",
    "Click a <b>knob</b>, then move a knob or fader on your controller: that CC now controls it.",
    "Right-click a pad or knob in learn mode to clear its mapping. <b>Esc</b> cancels or leaves learn mode.",
    "Outside learn mode: right-click a knob for <b>Learn MIDI CC...</b>, or a pad to clear its notes.",
])
story += [note("Note and CC mappings are saved with your <b>project</b>, not with kits - they describe your controller.")]
story += [PageBreak()]

# 7 voices
story += [P("7  The voices", "h1"),
          P("Every voice responds to velocity: harder hits are louder and brighter (an accent, 127, sits about 3 dB over a "
            "normal hit, 100). Every voice has LEVEL and a room SEND. Each instrument owns two to four voices, so a "
            "new hit never cuts the last one's tail; when all are busy the oldest fades out in a few milliseconds. "
            "The two kicks step aside for the next kick in 6 ms, so their low ends never stack up. The closed hat "
            "chokes the open hat. Ranges and defaults below are exactly what the knobs show.")]

story += [P("Kick 1 and Kick 2 - hybrid kick", "h2"),
          P("Three components, all synthesized: <b>BODY</b> (the sine fundamental, 40-80 Hz region, with a two-stage "
            "pitch drop settling on TUNE), <b>PUNCH</b> (a second oscillator at twice the swept fundamental, 80-180 Hz, "
            "plus transient-driven saturation) and <b>CLICK</b> (a few cycles of a high sine and a band-passed noise "
            "tick, 1-5 kHz). Saturation sits after the envelope: the head is dense, the tail a clean, controlled sine. "
            "Kick 1 is voiced as the main foundation, Kick 2 as a rounder secondary or sub kick."),
          controls("k1", {"tune": "Where the pitch drop settles: the kick's note.",
                          "weight": "<b>Macro.</b> More fundamental, a phase-locked sub-octave (only while it stays above ~28 Hz), "
                                    "longer body, the low harmonics that carry on small speakers - and less click.",
                          "body": "How round and sustained the fundamental is: hold time and curve of the amplitude envelope.",
                          "punch": "Level of the harmonic punch layer and transient saturation; faster pitch sweep.",
                          "click": "Level of the attack transient that cuts through a dense mix.",
                          "drop": "Pitch-drop amount: the hit starts up to 16x above TUNE.",
                          "decay": "Length of the kick (stretched a little by WEIGHT).",
                          "drive": "Body saturation - density and harmonics, level-compensated.",
                          "tone": "Dark to bright: low-pass on body and punch, and the click's centre frequency."}),
          P("Kick 2 has the same controls (its own defaults: 42 Hz, more WEIGHT and BODY, less CLICK).", "cap")]

story += [CondPageBreak(3 * inch), P("Snare 1 and Snare 2 - dual resonator snare", "h2"),
          P("Two tunable resonators - the head's fundamental with a short pitch kick, and an FM-capable upper "
            "resonator (membrane mode) - plus snare-wire noise and an independent snap transient. The wires' level "
            "rides the head's motion, so the noise is part of the drum, not a burst on top of it. Snare 2 defaults to "
            "a tighter, brighter alternate snare."),
          controls("sn1", {"tune": "Pitch of the head; the wire band follows it.",
                           "body": "Level and length of the resonators - the tonal thickness.",
                           "noise": "Level of the snare wires.",
                           "snap": "The attack transient (high tick) and a sharper pitch kick.",
                           "decay": "Length of the wires (the resonators scale with it).",
                           "tone": "Brightness: wire band, FM index of the upper resonator, final low-pass.",
                           "drive": "Saturation of the whole snare, level-compensated.",
                           "balance": "From the low head resonator (0%) to the upper FM resonator (100%)."})]

story += [CondPageBreak(3 * inch), P("Closed Hat, Open Hat, Ride, Crash - six-operator FM cymbal", "h2"),
          P("One engine, four instruments with a shared metallic identity. Six sine operators sit on inharmonic "
            "ratios; ALGO picks how they modulate each other. Modulators fade faster than carriers, so the "
            "spectrum darkens as it rings; higher partials decay sooner than lower resonances (DAMP), and a low-pass "
            "falls over the tail - rides and crashes get depth instead of a flat wash. A noise burst excites the hit. "
            "WIDTH spreads the partials in stereo; the side signal is high-passed at 350 Hz so lows never widen."),
          controls("hhc", {"tune": "Pitch of the whole cluster, in semitones.",
                           "metal": "Inharmonicity: from a classic analogue-hat ratio set to a harder, wider one; more cross-modulation.",
                           "shimmer": "Slow independent drift of each operator's pitch and pan, and longer-lived modulation.",
                           "body": "A resonant low-mid peak and longer low partials - the thud of a hat, the bell of a ride.",
                           "bright": "High-pass position (24 dB/oct) and how open the top end starts.",
                           "decay": "Length (each cymbal has its own range: closed hat 20-600 ms, open hat 0.1-2.5 s, ride / crash 0.8-10 s).",
                           "mod": "FM index: from pure partials to dense, noisy metal.",
                           "width": "Stereo spread of the partials.",
                           "damp": "How much faster upper partials die, and how far the tail darkens.",
                           "algo": "The modulation algorithm (see below)."}),
          Spacer(1, 6),
          table([["ALGO", "STRUCTURE", "CHARACTER"],
                 ["1 PAIRS", "Three modulator-carrier pairs", "The classic metallic cluster - hats"],
                 ["2 TWIN STACK", "Two 3-operator chains", "Denser and brighter - hard hats"],
                 ["3 CROSS RING", "Pairs modulating each other", "Clangy, ring-modulated - chinas, metal hits"],
                 ["4 BELL TREE", "One modulator over three carriers + a pair", "Bell-like, pitched - rides"],
                 ["5 SWARM", "A six-operator chain, all heard", "Dense and noisy - open hats, crashes"],
                 ["6 GONG", "Two-level tree", "Deep, complex, slowly evolving - gongs, dark rides"]],
                [1.2 * inch, 2.4 * inch, 2.9 * inch]),
          P("Open Hat, Ride and Crash have the same controls with their own defaults: ride on BELL TREE, crash on SWARM.", "cap")]

story += [CondPageBreak(3 * inch), P("Lo Tom and Hi Tom - tuned resonator tom", "h2"),
          P("Three interacting modes with a pitch drop: mode 1 is the fundamental and frequency-modulates modes 2 and 3; "
            "their motion feeds gently back. The pitch settles cleanly, so the toms can be played as melodic percussion."),
          controls("toml", {"tune": "The tom's pitch.", "drop": "Pitch drop at the hit (up to an octave).",
                            "body": "Weight in the fundamental plus a resonant low-mid peak.",
                            "fm": "Mode 1 modulating modes 2 and 3 - from round to snarling.",
                            "harm": "Upper modes from harmonic (2x, 3x: round, synthetic) to membrane ratios (1.59x, 2.14x).",
                            "decay": "Length.", "damp": "How much faster the upper modes die.",
                            "drive": "Saturation, level-compensated."}),
          P("Hi Tom: same controls, tuned higher (150 Hz).", "cap")]

story += [CondPageBreak(2.5 * inch), P("Percussion and FX", "h2"),
          P("Each has TUNE, DECAY, LEVEL, SEND and two character controls.")]
perc = [("rim", "Rim", "Two resonant modes struck by an impulse: side stick, clave, wood block.",
         {"click": "The bright stick transient.", "wood": "Ring and body of the modes - from dry tick to woody tone."}),
        ("clap", "Clap", "A train of filtered noise bursts and a tail.",
         {"tune": "Centre of the clap's band.", "spread": "Spacing and number of bursts - tight to loose.", "grit": "Harder, denser grain and a sharper peak."}),
        ("shaker", "Shaker", "A particle model: random grains ringing two resonators.",
         {"tune": "Resonator pitch - bright tambourine to dark shaker.", "grain": "Grain density.", "shape": "Sharp hit (0) to a swung, rising 'shh-k'."}),
        ("bell", "Bell", "Three-operator FM with a cowbell-style second partial.",
         {"ratio": "Modulator ratio: whole numbers tonal, in-between values metallic.", "index": "Brightness / clang of the attack."}),
        ("zap", "Zap", "A feedback-FM sine with a falling pitch sweep: lasers and zaps.",
         {"tune": "Start pitch of the sweep.", "sweep": "Depth (up to 6 octaves down) and speed of the fall.", "bite": "Feedback - from pure sine to buzzy saw."}),
        ("phantom", "Phantom", "Noise exciting two tuned, damped comb resonators in stereo: a ghostly, metallic hit or a reversed swell.",
         {"tune": "Comb pitch.", "swell": "From a struck hit (0) to a reversed swell that rises over the decay, then cuts.",
          "drift": "Slow pitch drift between the two combs - motion and width."})]
for prefix, title, desc, d in perc:
    story += [KeepTogether([P(title, "h3"), P(desc), controls(prefix, d, accent=colors.HexColor("#3A1F4A"))])]
story += [PageBreak()]

# 8 bus
story += [P("8  The drum bus and the 12AX7", "h1"),
          shot("view_master.png", caption="MASTER: the bus in signal-flow order, every voice's room send, and the multi-out map."),
          P("Signal flow: voices -> room return joins the bus -> <b>TUBE</b> -> <b>TRANSIENT</b> -> <b>COMPRESSOR</b> -> "
            "<b>STEREO</b> -> <b>OUTPUT</b>. Every stage is gentle by default: the voices are meant to sound finished on "
            "their own, without a heavy master chain.")]
story += [P("Tube // 12AX7 triode", "h2"),
          P("A model of a 12AX7 (ECC83) common-cathode gain stage: the curve is solved from a published triode model on "
            "a 100 kOhm / 300 V load line, with grid current softly clamping positive swings and cathode \"sag\" that "
            "compresses and colours sustained loud passages. It mostly adds second harmonic - warmth and density - and "
            "more of it the harder you drive. The stage is normalised to unity gain at low level, so DRIVE changes the "
            "character, not the volume. It runs at 2x oversampling."),
          P("<b>Click the tube</b> (or TUBE ON) to engage it: the heater glows amber, brightening with DRIVE and with the "
            "signal through it, and cools down when you switch it off."),
          controls("tube", {"on": "Engages the tube (fades in / out, no click).",
                            "drive": "How hard the signal hits the grid - from barely there to thick and compressed.",
                            "bias": "Operating point: further from zero = earlier cutoff on one side = more asymmetry and even harmonics.",
                            "mix": "Blend of the tube with the untouched signal (sample-aligned, no phasing).",
                            "out": "Output trim after the tube."}, accent=colors.HexColor("#4A3018")),
          P("The tube adds 23 samples of latency, reported to your DAW, and the same whether it is on or off.", "cap")]
story += [P("Transient", "h2"),
          controls("trans", {"attack": "Push (+) or soften (-) the front of every hit.",
                             "sustain": "Bring up (+) or tighten (-) the tails. Both at 0% = bypassed."})]
story += [P("Bus compressor", "h2"),
          controls("comp", {"on": "Switches the compressor.", "thresh": "Level where compression starts (soft 6 dB knee).",
                            "ratio": "How strongly it compresses above the threshold.", "attack": "How fast it grabs.",
                            "release": "How fast it lets go.", "mix": "Parallel blend with the uncompressed bus."}, accent=colors.HexColor("#4A1A44")),
          P("Its side-chain is high-passed at 90 Hz so the kick doesn't pull the whole bus down; make-up gain is "
            "automatic. The GR meter shows the gain reduction.")]
story += [P("Room", "h2"),
          controls("room", {"size": "Size and length of the room (about 0.25 to 1.8 s).",
                            "damp": "How dark it is.", "level": "Room return level."}),
          P("A short, dark feedback-delay-network room. Its input is high-passed at 160 Hz, so kicks and lows never wash. "
            "Each voice's SEND (on its strip, and all together in MASTER) sets how much reaches it.")]
story += [P("Stereo and output", "h2"),
          controls("width", {"amount": "Stereo width of the bus (0 = mono, 100% = as is, 200% = wider).",
                             "mono": "Everything below this frequency is kept mono - kick and bass stay centred."}),
          Spacer(1, 4),
          controls("master", {"level": "Output level.", "protect": "Transparent peak protection near full scale - "
                              "stacked hits round off instead of clipping. Not a loudness maximiser."})]
story += [PageBreak()]

# 9 multiout
story += [P("9  Multi-out", "h1"),
          P("Besides the main stereo output, Dark Skies has <b>one stereo output per pad</b> (16), named after the pads. "
            "They are off until you switch them on in your DAW. A pad whose output is on plays <b>only</b> there, dry - "
            "no room send, no tube, transient or compressor - so it can have its own mixer channel and effects. It is "
            "delayed to stay sample-aligned with the main mix; OUTPUT LEVEL and PROTECT still apply. With no extra "
            "outputs on, nothing changes.")]
story += bullets([
    "<b>Cubase:</b> in the VST Instruments rack, click the <i>Activate Outputs</i> arrow next to Dark Skies and tick the pads you want.",
    "<b>Reaper:</b> in the plug-in window, the routing button (I/O) lets you send outputs to new tracks.",
    "<b>Bitwig / Ableton:</b> add the chains / tracks for the extra outputs from the device's output chooser.",
    "The MASTER view shows which pads are currently on their own outputs.",
])
story += [PageBreak()]

# 10 sequencer
story += [P("10  The sequencer (SEQ VIEW)", "h1"),
          P("A step sequencer with one line per pad, in pad (note) order. It follows your DAW: press play and the selected "
            "pattern plays in time, loops with the DAW's loop and follows the song position. With the DAW stopped, "
            "<b>PLAY</b> runs it on its own clock."),
          shot("view_seq.png", caption="SEQ VIEW: here the closed hat runs 7 steps, the ride 5 and the bell 11 against 16- and 32-step lines.")]
story += [P("Programming steps", "h2")]
story += bullets([
    "<b>Click</b> a cell: off, <b>on</b> (velocity 100), <b>accent</b> (127, magenta), off.",
    "<b>Drag sideways</b> to paint along the line; <b>drag up/down</b> on a lit cell to set its velocity.",
    "<b>Right-click</b> a cell for <b>probability</b> (100/75/50/25/10%), <b>roll</b> (x2, x3, x4, x6 or x8 hits inside the "
    "step) and <b>shift</b> (up to 7/8 of a step early or late).",
    "A pattern has up to <b>32 steps</b>; <b>BAR 1 / BAR 2</b> picks which 16 you see.",
])
story += [P("Polyrhythm: a length per line", "h2"),
          P("Every line has its own <b>LEN</b>, 1 to 32 steps. A line shorter than the others simply repeats, so lines of "
            "different lengths drift against each other and meet again later: closed hat on 7 against a 16-step kick "
            "lines up only every 112 steps; add a bell on 11 and the full cycle is 1232 steps. Lines stay locked to the "
            "song position, so looping or jumping in your DAW keeps everything in time."),
          P("Drag LEN up/down, use the mouse wheel, or right-click it for a list (with odd lengths for polyrhythms, and "
            "<i>Set all tracks</i>).")]
story += [P("Each line", "h2"),
          table([["CONTROL", "WHAT IT DOES"],
                 ["Pad name", "Click to hear it. Right-click: copy / paste / clear the line, or edit the voice in PAD VIEW."],
                 ["NOTE", "The MIDI note that plays this pad. Click to learn or pick one."],
                 ["M / S", "Mute / solo in the sequencer (DAW-automatable)."],
                 ["SW", "Lit: the line follows the pattern's SWING; off: straight."],
                 ["R", "Live roll: hold to repeat the pad at the ROLL rate, in time."],
                 ["LEN", "Line length, 1-32 steps."]], [1.1 * inch, 5.4 * inch])]
story += [P("Header", "h2")]
story += bullets([
    "<b>INT / MIDI / BOTH</b> - what plays the pads while the DAW plays: the selected pattern, only your MIDI notes "
    "(pads, and patterns while their trigger key is held), or both (default).",
    "<b>TEMPO</b> - for PLAY with the DAW stopped (click for presets and <i>Sync to the DAW's tempo</i>).",
    "<b>ROLL</b> - live roll rate. <b>SWING</b> - 50% (straight) to 83%. <b>PLAY</b>, <b>REC</b> (records pads you play "
    "into the playing pattern), <b>CLEAR</b> (click twice).",
])
story += [P("Patterns, trigger keys, files, song", "h2")]
story += bullets([
    "<b>16 pattern slots.</b> Click one to select it. Each has a <b>trigger key</b> (default notes 84-99, above the GM map): "
    "hold it and that pattern plays in time - put the keys in a MIDI clip to arrange patterns.",
    "Right-click a slot to learn its key, copy / paste, clear, or save / load just that pattern.",
    f"<b>SAVE / LOAD</b> next to the slots: whole sets (16 patterns + song) or single patterns, as {mono('.dspat')} files "
    "shared by the plug-in and the Standalone. A * marks unsaved changes.",
    "<b>Song mode:</b> up to 64 entries (pattern, LOOP or END) in the strip at the bottom; each lasts as long as its "
    "pattern's longest line.",
    "Patterns are saved with your project; the Standalone also autosaves every couple of seconds.",
])
story += [PageBreak()]

# 11 presets
story += [P("11  Kits and voice presets", "h1"),
          P("Kits", "h2"),
          P(f"A <b>kit</b> stores every sound and bus setting. Click the LCD for the kit menu (or step with the arrows), "
            f"<b>Save As...</b> your own ({mono('.dspatch')} files in your user folder) and open the folder. Pad layouts, "
            "MIDI mappings and patterns are not part of a kit. Each factory kit picks a voice preset for every pad - "
            "their names appear under the voices' titles in RACK VIEW - and a drum-bus character, and is gain-staged so "
            "all kits play at a similar loudness with peaks below the output protection."),
          table([["BUS CHARACTER", "WHAT IT SETS"],
                 ["CLEAN", "A touch of tube, light compression, a little room."],
                 ["WARM", "More tube and bias (even harmonics), moderate compression."],
                 ["HOT", "Driven tube, 3:1 compression, extra attack."],
                 ["CRUSH", "Tube pushed hard, 4:1 parallel compression - industrial density."],
                 ["HALL", "Bigger, darker room, wider stereo."],
                 ["TIGHT", "Small room, transients up, tails down."],
                 ["WIDE", "Medium room, 150% width (lows stay mono)."]], [1.5 * inch, 5.0 * inch])]
krows = [["KIT", "BUS", "KICK / SNARE / HATS / RIDE"]] + [["<b>INIT</b>", "-", "Every control at its default."]]
for name, bus, presets in KIT_ROWS:
    pr = [x.strip().strip('"') for x in presets.split(",")]
    krows.append([f"<b>{name}</b>", bus.upper(), f"{pr[0].title()} / {pr[2].title()} / {pr[4].title()}, {pr[5].title()} / {pr[6].title()}"])
story += [Spacer(1, 8), table(krows, [1.8 * inch, 0.7 * inch, 4.0 * inch]),
          P(f"{len(KITS)} factory kits.", "cap"), PageBreak()]
story += [P("Voice presets", "h2"),
          P("A <b>voice preset</b> loads one instrument's sound - every control except LEVEL and SEND, so your mix "
            "stays. Click a voice's title in RACK VIEW, or <b>VOICE PRESETS</b> in PAD VIEW. Kick presets load into either "
            "kick, snare presets into either snare, hat presets into either hat, ride / crash presets into either "
            "cymbal, tom presets into either tom; each percussion / FX voice has its own set.")]
cats = {}
for c, n in PRESETS: cats.setdefault(c, []).append(n)
names = {"DeepKicks": "DEEP KICKS", "HardKicks": "HARD KICKS", "DarkSnares": "DARK SNARES",
         "MetallicHats": "METALLIC HATS", "RidesCrashes": "RIDES &amp; CRASHES", "SynthToms": "SYNTH TOMS",
         "Rims": "RIMS + WOOD", "Claps": "CLAPS", "Shakers": "SHAKERS", "Bells": "BELLS", "Zaps": "ZAPS", "Phantoms": "PHANTOMS"}
story += [table([["CATEGORY", "PRESETS"]] + [[f"<b>{names[c]}</b> ({len(v)})", ", ".join(v)] for c, v in cats.items()],
                [1.6 * inch, 4.9 * inch]),
          P(f"{len(PRESETS)} voice presets in {len(cats)} categories.", "cap"), PageBreak()]

# 12 tips
story += [P("12  Sound design tips", "h1")]
tips = [("Huge, clean techno kick", "Kick: TUNE 45-48 Hz, WEIGHT 70%+, BODY 75%, PUNCH 50%, CLICK 25%, DECAY 0.8-1 s. "
                                    "Keep DRIVE low and let the tube add density on the bus."),
        ("Kick that cuts", "Raise CLICK and TONE rather than PUNCH; a little bus TRANSIENT attack helps too."),
        ("Sub layer", "Kick 2: WEIGHT 90-100%, CLICK 10%, PUNCH 20%, long DECAY, LEVEL low. Play it with Kick 1."),
        ("Rumble", "Kick: long DECAY, DRIVE 50%+, TONE low; tube BIAS up for more even harmonics. (The room is "
                   "high-passed, so it never muddies the low end.)"),
        ("Dense snare", "Snare: BODY 70%+, NOISE 60%, BALANCE 40%, DRIVE 35%, a touch of ROOM send."),
        ("Ticking hats", "Closed hat: DECAY 30-50 ms, METAL 30%, BRIGHT 80%, ALGO 1. Run the line at 7 or 9 steps."),
        ("Dark, deep ride", "Ride: ALGO 6 GONG or 4 BELL TREE, TUNE -2, SHIMMER 65%, DAMP 45%, DECAY 4-5 s."),
        ("Melodic toms", "Toms: HARM 0%, DROP 10-15%, FM low; MIDI-learn notes and play them as a bassline."),
        ("Hypnotic polyrhythm", "Bell LEN 11, Shaker LEN 6, Rim LEN 5 over a 16-step kick; small probabilities on the rim."),
        ("Glue", "Tube DRIVE 30-40%, compressor THRESH -14 dB, RATIO 2:1, MIX 60%.")]
story += [table([["IDEA", "TRY THIS"]] + [[f"<b>{a}</b>", b] for a, b in tips], [1.7 * inch, 4.8 * inch])]

# 13 troubleshooting
story += [P("13  Troubleshooting", "h1")]
trouble = [("No sound from the Standalone", "Options > Audio/MIDI Settings: check the output device. On Linux try another ALSA device, or JACK / pw-jack."),
           ("Pads play the wrong sounds", "Your controller sends other notes. Choose a PAD LAYOUT preset or use MIDI LEARN."),
           ("GM tom fills play other sounds", "Notes 43/45/47/50 belong to Kick 2, Phantom, Bell and Zap (section 4). Learn them onto the toms if you prefer."),
           ("Output sounds squashed", "Lower OUTPUT LEVEL or the voices' levels; check the compressor (GR meter) and the tube DRIVE."),
           ("Track is 23 samples late", "That's the tube's latency; your DAW compensates it automatically (plug-in delay compensation)."),
           ("DAW doesn't list Dark Skies", "Check the .vst3 folder is in your VST3 folder (section 2) and rescan."),
           ("Windows says the app is unsafe", "Click More info > Run anyway: the app isn't signed with a paid certificate.")]
story += [table([["PROBLEM", "WHAT TO DO"]] + [[f"<b>{a}</b>", b] for a, b in trouble], [2.0 * inch, 4.5 * inch]), PageBreak()]

# 14 credits
story += [P("14  Credits and license", "h1"),
          P("Dark Skies is free software: you can redistribute it and/or modify it under the terms of the <b>GNU Affero "
            "General Public License</b>, version 3 or (at your option) any later version. It is distributed in the hope "
            "that it will be useful, but <b>without any warranty</b>; see the LICENSE file."),
          P(f"Source code: {mono('https://github.com/LexLongcoding/DarkSkies')}. Dark Skies shares its editor, "
            "sequencer and MIDI system with DECU6000."),
          P("Built with", "h2")]
story += bullets(["<b>JUCE 8</b> (juce.com), used under the AGPLv3.",
                  "<b>VST 3 SDK</b> by Steinberg Media Technologies GmbH. VST is a trademark of Steinberg Media Technologies "
                  "GmbH; Dark Skies is not affiliated with Steinberg.",
                  "<b>Orbitron</b> by The League of Moveable Type (instanced as \"Decu Display\") and <b>Share Tech Mono</b> "
                  "by Carrois Type Design, both under the SIL Open Font License 1.1.",
                  "The 12AX7 curve uses Norman Koren's published triode model."])
story += [Spacer(1, 10), P(f"Dark Skies - Copyright (C) 2026 LexLongcoding. Manual for version {VERSION}.", "cap")]

doc = BaseDocTemplate(OUT, pagesize=letter, leftMargin=inch, rightMargin=inch, topMargin=0.85 * inch, bottomMargin=0.8 * inch,
                      title="Dark Skies User Manual", author="LexLongcoding",
                      subject=f"Dark Skies {VERSION} - digital drum synthesizer", creator="docs/manual/make_manual.py")
frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
doc.addPageTemplates([PageTemplate(id="cover", frames=[frame], onPage=on_cover), PageTemplate(id="body", frames=[frame], onPage=on_page)])
doc.build(story)
print("wrote", OUT, "-", len(SPECS), "parameters,", len(PRESETS), "voice presets,", len(KITS), "kits")
