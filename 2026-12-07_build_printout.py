"""Build the paper copy: the note to the future, then the source code.

Output: 2026-12-07_reading_clock_printout.pdf, letter pages at normal size.
Shrinking several pages onto one sheet is a separate step.

Run with the Python that has weasyprint, with the Homebrew libraries findable:
    DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib \\
        /opt/homebrew/Caskroom/miniforge/base/bin/python 2026-12-07_build_printout.py
"""
import hashlib
import html
import re
from pathlib import Path

from weasyprint import HTML

ROOT = Path(__file__).resolve().parent
NOTE = ROOT / "2026-12-07_note_to_the_future.md"
OUT = ROOT / "2026-12-07_reading_clock_printout.pdf"
SKETCH = "firmware/2026-12-04_reading_clock"
SOURCES = [
    f"{SKETCH}/2026-12-04_reading_clock.ino",
    f"{SKETCH}/digit_fonts.h",
    f"{SKETCH}/qr_encode.h",
    f"{SKETCH}/qr_setup.h",
    f"{SKETCH}/world_map.h",
    "firmware/2026-12-04_build_world_map.py",
    "firmware/2026-12-05_build_digit_fonts.py",
    "firmware/2026-12-05_build_setup_qr.py",
]
COLS = 100          # characters of source per printed line
CONT = "  .."       # stands in for the line number on a continued line


def inline(text):
    """Markdown inline marks to HTML: `code`, **bold**, *italic*."""
    out = html.escape(text, quote=False)
    out = re.sub(r"`([^`]+)`", r"<code>\1</code>", out)
    out = re.sub(r"\*\*([^*]+)\*\*", r"<b>\1</b>", out)
    out = re.sub(r"\*([^*]+)\*", r"<i>\1</i>", out)
    return out


def note_html(md):
    """The small part of Markdown the note uses. Anything else is an error."""
    lines = md.split("\n")
    out = []
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.strip() == "":
            i += 1
        elif line.startswith("# "):
            out.append(f"<h1>{inline(line[2:])}</h1>")
            i += 1
        elif line.startswith("## "):
            out.append(f"<h2>{inline(line[3:])}</h2>")
            i += 1
        elif line.startswith("- "):
            out.append("<ul>")
            while i < len(lines) and lines[i].startswith("- "):
                out.append(f"<li>{inline(lines[i][2:])}</li>")
                i += 1
            out.append("</ul>")
        elif re.match(r"\d+\. ", line):
            out.append("<ol>")
            while i < len(lines) and re.match(r"\d+\. ", lines[i]):
                out.append(f"<li>{inline(lines[i].split('. ', 1)[1])}</li>")
                i += 1
            out.append("</ol>")
        elif line.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append([c.strip() for c in lines[i].strip("|").split("|")])
                i += 1
            if len(rows) < 3 or set("".join(rows[1])) - set("-: "):
                raise ValueError(f"table without a header rule near: {line}")
            out.append("<table><tr>" + "".join(f"<th>{inline(c)}</th>" for c in rows[0]) + "</tr>")
            for r in rows[2:]:
                out.append("<tr>" + "".join(f"<td>{inline(c)}</td>" for c in r) + "</tr>")
            out.append("</table>")
        elif line[0] in "#>`\t " :
            raise ValueError(f"Markdown this script does not handle: {line!r}")
        else:
            out.append(f"<p>{inline(line)}</p>")
            i += 1
    return "\n".join(out)


def listing(rel):
    """One source file as numbered lines, long lines continued."""
    data = (ROOT / rel).read_bytes()
    text = data.decode("ascii")          # raises if the file is not plain ASCII
    if "\t" in text or "\r" in text:
        raise ValueError(f"{rel} has tabs or carriage returns; the listing would not be exact")
    if not text.endswith("\n"):
        raise ValueError(f"{rel} does not end with a newline")
    src = text[:-1].split("\n")
    printed = []
    for n, line in enumerate(src, start=1):
        if line != line.rstrip():
            raise ValueError(f"{rel}:{n} has trailing spaces; they would be lost on paper")
        chunks = [line[k:k + COLS] for k in range(0, len(line), COLS)] or [""]
        for j, chunk in enumerate(chunks):
            label = f"{n:4d}" if j == 0 else CONT
            printed.append(html.escape(f"{label} {chunk}".rstrip(), quote=False))
    info = {
        "rel": rel,
        "id": re.sub(r"[^a-z0-9]", "-", rel.lower()),
        "lines": len(src),
        "bytes": len(data),
        "sha": hashlib.sha256(data).hexdigest(),
    }
    return info, "\n".join(printed)


CSS = """
@page { size: letter; margin: 0.6in 0.5in 0.6in 0.5in;
  @top-left { content: string(head); font: 8pt Georgia; }
  @top-right { content: "page " counter(page) " of " counter(pages); font: 8pt Georgia; } }
body { font: 11pt/1.4 Georgia, serif; color: #000; margin: 0; }
.note { margin: 0 0.5in; string-set: head "Reading clock: note to the future"; }
h1 { font-size: 20pt; line-height: 1.2; margin: 0 0 12pt; }
h2 { font-size: 13pt; margin: 16pt 0 5pt; break-after: avoid; }
p { margin: 0 0 7pt; }
ul, ol { margin: 0 0 7pt; padding-left: 20pt; }
li { margin-bottom: 3pt; }
code { font: 9.5pt Menlo, monospace; }
table { border-collapse: collapse; margin: 4pt 0 9pt; width: 100%; }
th, td { border: 0.5pt solid #000; padding: 3pt 5pt; text-align: left; vertical-align: top; font-size: 10pt; }
.front { margin: 14pt 0.5in 0; string-set: head "Reading clock: source code"; }
.front td, .front th { font-size: 9pt; }
.sha { font: 6.5pt Menlo, monospace; word-break: break-all; }
.file h3 { font: bold 9pt Menlo, monospace; margin: 10.6pt 0 2pt; break-after: avoid; string-set: head content(); }
.file .meta { font: 6.5pt Menlo, monospace; margin: 0 0 4pt; break-after: avoid; }
pre { font: 8.5pt/10.6pt Menlo, monospace; margin: 0; white-space: pre; }
a { color: #000; text-decoration: none; }
a.pg::after { content: target-counter(attr(href), page); }
"""


def main():
    files = [listing(rel) for rel in SOURCES]
    rows = "".join(
        f"<tr><td><code>{html.escape(f['rel'])}</code></td>"
        f"<td><a class='pg' href='#{f['id']}'></a></td><td>{f['lines']}</td><td>{f['bytes']}</td>"
        f"<td class='sha'>{f['sha']}</td></tr>"
        for f, _ in files
    )
    front = f"""<div class="front"><h1>The source code</h1>
<p>The pages after this one are the program, exactly as it was when this was printed. Typed back in
character for character, each file gives the SHA-256 checksum in the table below.</p>
<ul>
<li>The number at the left of a line is its line number in the file. It is not part of the file.
One space separates it from the line.</li>
<li>A line longer than {COLS} characters continues on the next printed line, which has
<code>..</code> in place of a number. Join the pieces with nothing between them.</li>
<li>The files are plain ASCII with no tab characters. Every line, including the last, ends with one
newline character (byte 10). No line ends in a space.</li>
<li>The zero has a slash through it. The letter O does not.</li>
</ul>
<table><tr><th>File</th><th>Page</th><th>Lines</th><th>Bytes</th><th>SHA-256</th></tr>{rows}</table>
<p>The first five files are the program. The last three are Python scripts that made the tables in
three of the header files; the program builds without them.</p></div>"""
    body = [f'<div class="note">{note_html(NOTE.read_text())}</div>', front]
    for f, text in files:
        body.append(
            f'<div class="file" id="{f["id"]}"><h3>{html.escape(f["rel"])}</h3>'
            f'<div class="meta">{f["lines"]} lines, {f["bytes"]} bytes, SHA-256 {f["sha"]}</div>'
            f"<pre>{text}</pre></div>"
        )
    doc = HTML(string=f"<meta charset='utf-8'><style>{CSS}</style>" + "\n".join(body)).render()
    doc.write_pdf(OUT)
    print(f"{OUT.name}: {len(doc.pages)} pages")


if __name__ == "__main__":
    main()
