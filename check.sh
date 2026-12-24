#!/bin/bash
#
# Exercise 4 - play capture-the-flag matches. Don't modify (the tournament uses its own copy).
#
#   ./check.sh                                  my_team against every other team in teams/, on every
#                                               arena in arenas/, SEEDS seeds, each side once; a table
#   ./check.sh match BLUE RED [MAP] [SEED]      one match without the window; prints the result
#   ./check.sh watch BLUE RED [MAP] [SEED]      one match in the ARGoS window
#
# BLUE and RED are folder names in teams/ (compile first: ./compile_ws.sh), e.g. my_team, rushers.
# MAP is an arena file (default arenas/two_rooms.map); SEED a number (default 1): the same seed
# replays the same match exactly.
# SEEDS=5 ./check.sh plays 5 seeds per pairing (default 3). TRACE=1 ./check.sh match ... also writes
# every robot's position, every step, to a .csv file next to the result.
#
set -uo pipefail
cd "$(dirname "$0")"

MATCH_TIME=300           # s: a match without a capture is a draw after 5 minutes
SEEDS=${SEEDS:-3}
OUT=build/matches
DEFAULT_MAP=arenas/two_rooms.map

# write_argos BLUE RED MAP SEED NAME GUI(0|1): writes $OUT/NAME.argos
write_argos() {
   local blue=$1 red=$2 map=$3 seed=$4 name=$5 gui=$6 trace=""
   [ "${TRACE:-0}" = 1 ] && trace="trace=\"$OUT/$name.csv\""
   local vis="<visualization />"
   if [ "$gui" = 1 ]; then
      vis="<visualization>
    <qt-opengl show_boundary=\"false\">
      <user_functions library=\"build/lib/libctf_referee\" label=\"ctf_qt_user_functions\" />
      <camera><placements>
        <placement index=\"0\" position=\"0,0,4.2\" look_at=\"0,0,0\" up=\"0,1,0\" lens_focal_length=\"30\" />
      </placements></camera>
    </qt-opengl>
  </visualization>"
   fi
   local robots="" t k x
   for t in blue red; do
      for k in 0 1 2 3 4 5; do
         # a parking spot, the two teams far apart; the referee moves every robot to its spawn block
         x=$(awk -v t=$t -v k=$k 'BEGIN { printf "%.2f", (t == "blue" ? -2.4 : 1.65) + 0.15 * k }')
         robots+="
    <pipuck id=\"$t$k\" led_medium=\"leds\" camera_aperture=\"84\" rab_range=\"1.5\" rab_data_size=\"32\">
      <body position=\"$x,-1.55,0\" orientation=\"0,0,0\" />
      <controller config=\"$t\" />
    </pipuck>"
      done
   done
   mkdir -p "$OUT"
   cat > "$OUT/$name.argos" <<EOF
<?xml version="1.0" ?>
<argos-configuration>
  <framework>
    <system threads="0" />
    <experiment length="$MATCH_TIME" ticks_per_second="10" random_seed="$seed" />
  </framework>
  <controllers>
$(for t in blue red; do team=$blue; [ $t = red ] && team=$red; cat <<EOC
    <ctf_team_$team library="build/lib/libctf_team_$team" id="$t">
      <actuators>
        <pipuck_differential_drive implementation="default" />
        <range_and_bearing implementation="default" />
      </actuators>
      <sensors>
        <positioning implementation="default" />
        <colored_blob_omnidirectional_camera implementation="rot_z_only" medium="leds" noise_std_dev="0.02" show_rays="false" />
        <pipuck_rangefinders implementation="default" range="0.3" />
        <range_and_bearing implementation="medium" medium="rab_$t" show_rays="false" />
      </sensors>
      <params />
    </ctf_team_$team>
EOC
done)
  </controllers>
  <loop_functions library="build/lib/libctf_referee" label="ctf_referee"
                  map="$map" blue_team="$blue" red_team="$red" result="$OUT/$name.txt" $trace />
  <arena size="5, 3.6, 1" center="0,0,0.5">
    <light id="flag_blue" position="0,0,0.03" orientation="0,0,0" color="cyan" intensity="1" medium="leds" />
    <light id="flag_red" position="0,0,0.03" orientation="0,0,0" color="magenta" intensity="1" medium="leds" />$robots
  </arena>
  <physics_engines><dynamics2d id="dyn2d" /></physics_engines>
  <media>
    <led id="leds" />
    <range_and_bearing id="rab_blue" />
    <range_and_bearing id="rab_red" />
  </media>
  $vis
</argos-configuration>
EOF
}

run_one() {   # run_one BLUE RED MAP SEED NAME
   rm -f "$OUT/$5.txt"
   write_argos "$1" "$2" "$3" "$4" "$5" 0
   argos3 -z -c "$OUT/$5.argos" > "$OUT/$5.log" 2>&1
   [ -s "$OUT/$5.txt" ] || echo "result=crashed (see $OUT/$5.log)" > "$OUT/$5.txt"
}

field() { head -1 "$1" 2>/dev/null | grep -o "$2=[^ ]*" | head -1 | cut -d= -f2; }

need_team() {
   [ -f "build/lib/libctf_team_$1.so" ] || { echo "no team '$1': is there a folder teams/$1, and did you run ./compile_ws.sh?" >&2; exit 1; }
}
[ -f build/lib/libctf_referee.so ] || { echo "Compile the workspace first: ./compile_ws.sh" >&2; exit 1; }

name_of() { echo "$1__$2__$(basename "$3" .map)__$4"; }

case "${1:-all}" in
   match|watch)
      [ $# -ge 3 ] || { echo "usage: ./check.sh $1 BLUE RED [MAP] [SEED]" >&2; exit 2; }
      need_team "$2"; need_team "$3"
      map=${4:-$DEFAULT_MAP}; seed=${5:-1}
      [ -f "$map" ] || { echo "no arena file '$map'" >&2; exit 2; }
      name=$(name_of "$2" "$3" "$map" "$seed")
      if [ "$1" = match ]; then
         run_one "$2" "$3" "$map" "$seed" "$name"; cat "$OUT/$name.txt"
      else
         write_argos "$2" "$3" "$map" "$seed" "${name}_gui" 1 && argos3 -c "$OUT/${name}_gui.argos"
      fi
      exit 0 ;;
   _run) run_one "$2" "$3" "$4" "$5" "$6"; exit 0 ;;   # internal: the parallel runs below
   all) ;;
   *) echo "usage: ./check.sh [match|watch BLUE RED [MAP] [SEED]]" >&2; exit 2 ;;
esac

need_team my_team
OPPONENTS=$(for d in teams/*/; do t=$(basename "$d"); [ "$t" != my_team ] && [ -f "build/lib/libctf_team_$t.so" ] && echo "$t"; done)
JOBS=$(mktemp)
for opp in $OPPONENTS; do
   for map in arenas/*.map; do
      for seed in $(seq 1 "$SEEDS"); do
         echo "my_team $opp $map $seed $(name_of my_team "$opp" "$map" "$seed")" >> "$JOBS"
         echo "$opp my_team $map $seed $(name_of "$opp" my_team "$map" "$seed")" >> "$JOBS"
      done
   done
done
echo "Playing $(wc -l < "$JOBS") matches..."
xargs -P "$(nproc)" -L 1 "$0" _run < "$JOBS"
rm -f "$JOBS"

echo
printf "  %-12s %-16s %4s %4s %4s %7s\n" opponent arena won drawn lost points
total=0
for opp in $OPPONENTS; do
   for map in arenas/*.map; do
      w=0; d=0; l=0
      for seed in $(seq 1 "$SEEDS"); do
         for f in "$OUT/$(name_of my_team "$opp" "$map" "$seed").txt" "$OUT/$(name_of "$opp" my_team "$map" "$seed").txt"; do
            case "$(field "$f" winner)" in
               my_team) w=$((w + 1)) ;;
               -) d=$((d + 1)) ;;
               "") echo "  $f: $(head -1 "$f")" ;;
               *) l=$((l + 1)) ;;
            esac
         done
      done
      p=$((3 * w + d)); total=$((total + p))
      printf "  %-12s %-16s %4d %4d %4d %7d\n" "$opp" "$(basename "$map" .map)" $w $d $l $p
   done
done
echo "  total points: $total   (win 3, draw 1, loss 0)"
