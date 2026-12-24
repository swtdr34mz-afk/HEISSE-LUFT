# all pictures of the plugin: sh frames.sh OUT (about half an hour on two cores)
set -e; cd "$(dirname "$0")"; mkdir -p $1; python3 engrave.py $1
for d in 0 0.5 1; do DOWN=$d python3 sax.py $1 200 40; mv $1/sax.png $1/sax$d.png; done
python3 front.py $1 200 40 panel; python3 front.py $1 200 48 lit 640 718 220 222
