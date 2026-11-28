# Asciidoctor's man page preamble uses groff-only syntax without guarding
# it; classic troff/nroff (AIX, HP-UX, Solaris) knows neither \n[...] nor
# .als. Guard them with the classic \n(.g register like the rest does.
s/^\.ss \\n\[\.ss\] 0$/.if \\n(.g .ss \\n[.ss] 0/
s/^\.if \\n\[\.g\] \\{\\$/.if \\n(.g \\{\\/
s/^\.als MTO URL$/.if \\n(.g .als MTO URL/
