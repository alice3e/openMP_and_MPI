#!/bin/bash

python generate_data.py random 500
python generate_data.py diag 500
python generate_data.py lower_triag 500
python generate_data.py upper_triag 500
python generate_data.py block 10 500

python generate_data.py random 2000
python generate_data.py diag 2000
python generate_data.py lower_triag 2000
python generate_data.py upper_triag 2000
python generate_data.py block 100 2000

python generate_data.py random 10000
python generate_data.py diag 10000
python generate_data.py lower_triag 10000
python generate_data.py upper_triag 10000
python generate_data.py block 100 10000
python generate_data.py block 500 10000
python generate_data.py block 1000 10000
python generate_data.py block 2500 10000
