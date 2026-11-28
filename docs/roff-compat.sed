# Asciidoctor's man page preamble uses groff-only syntax without guarding
# it; classic troff/nroff (AIX, HP-UX, Solaris) knows neither \n[...] nor
# .als. Guard them with the classic \n(.g register like the rest does.
s/^\.ss \\n\[\.ss\] 0$/.if \\n(.g .ss \\n[.ss] 0/
s/^\.if \\n\[\.g\] \\{\\$/.if \\n(.g \\{\\/
s/^\.als MTO URL$/.if \\n(.g .als MTO Lk/
# Classic troff macro names have two characters: ".de URL" defines "UR"
# with end marker ".L" and silently swallows the rest of the page.
s/^\.de URL$/.de Lk/
s/^\.  am URL$/.  am Lk/
s/^\.URL /.Lk /
# \(rs (backslash) is a groff glyph; classic troff drops it, \e works in both
s/\\(rs/\\e/g
