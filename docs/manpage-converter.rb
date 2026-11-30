# Asciidoctor extension for the man pages, loaded by adoc2man.sh.
#
# Render definition lists with .TP like classic man pages do: the
# description starts on the term's line when the term fits the indent,
# and only below it otherwise.  Several terms sharing a description get a
# .TP each, without space between them (.PD 0): classic -man can't wrap a
# tag wider than the line.  .TP keeps the indent until the next paragraph
# macro, so the list ends with .PP.

class LibstatgrabManPageConverter < (Asciidoctor::Converter.for 'manpage')
  register_for 'manpage'

  def convert_dlist node
    return super if node.style == 'qanda'
    result = []
    result << %(.sp\n.B #{manify node.title}\n.br) if node.title?
    node.items.each do |terms, dd|
      terms.each_with_index do |dt, i|
        result << '.TP'
        result << '.PD 0' if i == 0 && terms.size > 1
        result << '.PD' if i > 0 && i == terms.size - 1
        result << (manify dt.text, whitespace: :normalize)
      end
      if dd
        result << (manify dd.text, whitespace: :normalize) if dd.text?
        result << dd.content if dd.blocks?
      end
    end
    result << '.PP'
    result.join "\n"
  end
end
