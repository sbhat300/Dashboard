To run:
cd firmware
source ~/.espressif/tools/activate_idf_v6.1.1.sh
idf.py build
idf.py -p /dev/ttyACM0 flash monitor