#!/bin/bash
# Pass the native Development executable as the optional first argument.
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved/Review
clang++ -std=c++20 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined \
  Source/Fshing/Voyage.cpp Tests/voyage_test.cpp -o Saved/Review/voyage
Saved/Review/voyage
clang++ -std=c++20 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined \
  Source/Fshing/Voyage.cpp Tests/fisheries_test.cpp -o Saved/Review/fisheries
Saved/Review/fisheries
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined \
  Tests/water_test.cpp -o Saved/Review/water
Saved/Review/water
clang++ -std=c++20 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined \
  Tests/camera_test.cpp -o Saved/Review/camera
Saved/Review/camera
game="${1:-$PWD/Tools/play.sh}"
for mode in Voyage Input; do
  log="$PWD/Saved/Review/$mode.log"
  if [ "$mode" = Voyage ]; then
    size=(-ResX=1440 -ResY=810)
  else
    size=(-ResX=1152 -ResY=864)
  fi
  "$game" -windowed "${size[@]}" -ForceRes -nosplash -nop4 -unattended "-${mode}Review" \
    -stdout -FullStdOutLogOutput > "$log" 2>&1 || { tail -40 "$log"; exit 1; }
  if grep -E "Error:|Fatal error|review FAILED|Failed to compile Material|Failed to find object.*(VolumetricClouds|Game/Sound)" "$log"; then exit 1; fi
  grep "$mode review PASSED" "$log"
done
test "$(grep -c 'Voyage shot' Saved/Review/Voyage.log)" -eq 18
