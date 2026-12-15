#!/bin/bash

REPO_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$REPO_ROOT/man/html"

mkdir -p "$OUT/css"
cp "$REPO_ROOT/man/css/style.css" "$OUT/css/style.css"

COMMANDS=(fccanalysis fccanalysis-build fccanalysis-combine fccanalysis-final
          fccanalysis-pin fccanalysis-plots fccanalysis-run fccanalysis-submit
          fccanalysis-test)
OTHER=(fccanalysis-script fccanalysis-final-script fccanalysis-plots-script
       fccanalysis-combine-script)

ALL_PAGES=("${COMMANDS[@]}" "${OTHER[@]}")

sidebar() {
  local current="$1"
  printf '<nav class="sidebar">\n'
  printf '<div class="sidebar-section"><h3>Commands</h3><ul>\n'
  for cmd in "${COMMANDS[@]}"; do
    if [ "$cmd" = "$current" ]; then
      printf '<li class="active"><a href="%s.html">%s</a></li>\n' "$cmd" "$cmd"
    else
      printf '<li><a href="%s.html">%s</a></li>\n' "$cmd" "$cmd"
    fi
  done
  printf '</ul></div>\n'
  printf '<div class="sidebar-section"><h3>Script Reference</h3><ul>\n'
  for cmd in "${OTHER[@]}"; do
    if [ "$cmd" = "$current" ]; then
      printf '<li class="active"><a href="%s.html">%s</a></li>\n' "$cmd" "$cmd"
    else
      printf '<li><a href="%s.html">%s</a></li>\n' "$cmd" "$cmd"
    fi
  done
  printf '</ul></div>\n'
  printf '</nav>\n'
}

# Rewrite existing permalink anchors in <dt> to link to the page instead of an id.
# mandoc outputs: <dt><a class="permalink" href="#name"><b>name</b></a></dt>
# We rewrite the href to name.html — no new anchor needed, avoids nested <a>.
linkify() {
  local html="$1"
  for page in "${ALL_PAGES[@]}"; do
    html=$(printf '%s' "$html" | sed "s|<a class=\"permalink\" href=\"#${page}\">|<a class=\"permalink\" href=\"${page}.html\">|g")
  done
  printf '%s' "$html"
}

generate() {
  local manfile="$1"
  local section="$2"
  local base="${manfile%.$section}"
  local title="${base}(${section})"
  local body
  body=$(mandoc -Thtml -Ofragment "$manfile")
  body=$(linkify "$body")

  {
    printf '<!DOCTYPE html>\n<html lang="en">\n<head>\n'
    printf '<meta charset="utf-8">\n'
    printf '<meta name="viewport" content="width=device-width, initial-scale=1">\n'
    printf '<title>%s — FCCAnalyses Manual</title>\n' "$base"
    printf '<link rel="stylesheet" href="css/style.css">\n'
    printf '</head>\n<body>\n'
    printf '<header class="site-header">\n<div class="header-inner">\n'
    printf '<a class="brand" href="https://fccanalyses.web.cern.ch/">FCCAnalyses</a>\n'
    printf '<nav class="breadcrumb">\n'
    printf '<a href="../">Manual Pages</a>\n'
    printf '<span>›</span>\n'
    printf '<span class="current">%s</span>\n' "$base"
    printf '</nav>\n'
    printf '<div class="ver-pick">\n'
    printf '<label for="ver-select">Version</label>\n'
    printf '<select id="ver-select">\n'
    printf '<option value="latest">Latest</option>\n'
    printf '<option value="dev">Dev</option>\n'
    printf '<option value="pre-edm4hep1">pre-edm4hep1</option>\n'
    printf '</select>\n'
    printf '</div>\n'
    printf '</div>\n</header>\n'
    printf '<script>\n'
    printf '(function(){\n'
    printf '  var sel=document.getElementById("ver-select");\n'
    printf '  var m=location.pathname.match(/\/man\/(latest|dev|pre-edm4hep1)\//);\n'
    printf '  if(m) sel.value=m[1];\n'
    printf '  sel.addEventListener("change",function(){\n'
    printf '    var newVer=this.value;\n'
    printf '    var m2=location.pathname.match(/\/man\/(?:latest|dev|pre-edm4hep1)\/(.*)/);\n'
    printf '    var file=m2?(m2[1]||"fccanalysis.html"):"fccanalysis.html";\n'
    printf '    if(!file||file==="index.html") file="fccanalysis.html";\n'
    printf '    var base=location.origin+"/FCCAnalyses/man/"+newVer+"/";\n'
    printf '    var target=base+file;\n'
    printf '    fetch(target,{method:"HEAD"})\n'
    printf '      .then(function(r){location.href=r.ok?target:base+"fccanalysis.html";})\n'
    printf '      .catch(function(){location.href=base+"fccanalysis.html";});\n'
    printf '  });\n'
    printf '})();\n'
    printf '</script>\n'
    printf '<div class="layout">\n'
    sidebar "$base"
    printf '<main class="content">\n%s\n</main>\n</div>\n</body>\n</html>\n' "$body"
  } > "$OUT/${base}.html"
}

cd "$REPO_ROOT/man/man1"
for f in *.1; do generate "$f" 1; done

cd "$REPO_ROOT/man/man7"
for f in *.7; do generate "$f" 7; done

# index.html redirects to fccanalysis.html so the version root has a landing page
printf '<!DOCTYPE html>\n<html><head><meta charset="utf-8">\n<meta http-equiv="refresh" content="0; url=fccanalysis.html">\n</head><body></body></html>\n' > "$OUT/index.html"
