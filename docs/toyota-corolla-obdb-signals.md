# Toyota Corolla — OBDb enhanced OBD signal reference

> Generated 2027-01-02 from **OBDb/Toyota-Corolla** (`signalsets/v3/default.json`): 306 commands, 1096 signals.

> **Source & license:** OBDb (github.com/OBDb), volunteer-maintained, confirmed on real cars. If you ship a *product* using OBDb data, OBDb asks you to register first (obdb@clutch.engineering, Pelican Discord). Personal/diagnostic use is fine.

## How to read a row

- **Mode** `22` = UDS ReadDataByIdentifier (send `22 <DID>`); `21` = ReadDataByLocalIdentifier (send `21 <LocalId>`).

- **CAN req→resp**: send the request frame to CAN ID `hdr`, the ECU replies on `rax` (usually `hdr`+8). Multi-frame replies (>7 bytes) need ISO-TP (the firmware already has it).

- **Years**: `from–to` model-year window the signal applies to; `all` = no restriction. Filter by your car's year.

- These are *enhanced* (non–standard-OBD-II) reads. Standard Mode $01 PIDs (RPM/speed/coolant/voltage) are already in the firmware separately.

## ECUs (header → type)

| CAN hdr | ECU |
|---|---|
| `7E0` | engine |
| `7E1` | transmission |
| `7E2` | hybridControl |
| `7E3` | battery |

Other request headers seen: 700/701 (global/engine cluster), 747/74F (HV battery cells), 750 (tire TPMS), 7B0/7B1 (body/brake), 7C0/7C4/7CC (climate/body), 7D2, 7E0/7E1/7E2/7E3.


## Signals by category


### Engine (436)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| +B | 21 | LocalId `01` | `7E2`→`7EA` | volts | all | `COROLLA_B` |
| Accelerator sensor volt %, 1 | 21 | LocalId `01` | `7E0`→`7E8` | percent | ?–2008 | `COROLLA_ACCEL_SENS_NO_1_VOLT_V3` |
| Accelerator sensor volt %, 1 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2018–2010 | `COROLLA_ACCEL_SENS_NO_1_VOLT_V2` |
| Accelerator sensor volt %, 1 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2026–2020 | `COROLLA_ACCEL_SENS_NO_1_VOLT` |
| Accelerator sensor volt %, 2 | 21 | LocalId `01` | `7E0`→`7E8` | percent | ?–2008 | `COROLLA_ACCEL_SENS_NO_2_VOLT_V3` |
| Accelerator sensor volt %, 2 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2018–2010 | `COROLLA_ACCEL_SENS_NO_2_VOLT_V2` |
| Accelerator sensor volt %, 2 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2026–2020 | `COROLLA_ACCEL_SENS_NO_2_VOLT` |
| Ambient temperature | 21 | LocalId `01` | `7E0`→`7E8` | celsius | ?–2008 | `COROLLA_AAT_V3` |
| Ambient temperature | 21 | LocalId `01` | `7E0`→`7E8` | celsius | 2026–2020 | `COROLLA_AAT` |
| Ambient temperature | 21 | LocalId `01` | `7E2`→`7EA` | celsius | all | `COROLLA_AAT_7E2` |
| Atmosphere pressure | 21 | LocalId `01` | `7E0`→`7E8` | kilopascal | ?–2008 | `COROLLA_ATMOSPHERE_PRESSURE_V3` |
| Atmosphere pressure | 21 | LocalId `01` | `7E0`→`7E8` | kilopascal | 2018–2010 | `COROLLA_ATMOSPHERE_PRESSURE_V2` |
| Atmosphere pressure | 21 | LocalId `01` | `7E0`→`7E8` | kilopascal | 2026–2020 | `COROLLA_ATMOSPHERE_PRESSURE` |
| Atmosphere pressure_7e2 | 21 | LocalId `01` | `7E2`→`7EA` | kilopascal | all | `COROLLA_ATMOSPHERE_P_7E2` |
| Calculated load_7e0 | 21 | LocalId `01` | `7E0`→`7E8` | percent | ?–2008 | `COROLLA_CALCULATED_LOAD_7E0_V3` |
| Calculated load_7e0 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2018–2010 | `COROLLA_CALCULATED_LOAD_7E0_V2` |
| Calculated load_7e0 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2026–2020 | `COROLLA_CALCULATED_LOAD_7E0` |
| Calculated load_7e2 | 21 | LocalId `01` | `7E2`→`7EA` | percent | all | `COROLLA_CALC_LOAD_7E2` |
| Coolant temp | 21 | LocalId `01` | `7E0`→`7E8` | celsius | ?–2008 | `COROLLA_COOLANT_TEMP_V3` |
| Coolant temp | 21 | LocalId `01` | `7E0`→`7E8` | celsius | 2018–2010 | `COROLLA_COOLANT_TEMP_V2` |
| Coolant temp | 21 | LocalId `01` | `7E0`→`7E8` | celsius | 2026–2020 | `COROLLA_COOLANT_TEMP` |
| DTC clear min, raw count | 21 | LocalId `01` | `7E2`→`7EA` | scalar | all | `COROLLA_DTC_CLEAR_MIN_RAW` |
| DTC clear warm up | 21 | LocalId `01` | `7E2`→`7EA` | scalar | all | `COROLLA_DTC_CLEAR_WARM_UP` |
| Engine coolant temperature_7e2 | 21 | LocalId `01` | `7E2`→`7EA` | celsius | all | `COROLLA_ECT_7E2` |
| Engine run time | 21 | LocalId `01` | `7E0`→`7E8` | seconds | ?–2008 | `COROLLA_ENGINE_RUN_TIME_V3` |
| Engine run time | 21 | LocalId `01` | `7E0`→`7E8` | seconds | 2018–2010 | `COROLLA_ENGINE_RUN_TIME_V2` |
| Engine run time | 21 | LocalId `01` | `7E0`→`7E8` | seconds | 2026–2020 | `COROLLA_ENGINE_RUN_TIME` |
| Engine run time | 21 | LocalId `01` | `7E2`→`7EA` | seconds | all | `COROLLA_ENG_RUN_TIME` |
| Intake air | 21 | LocalId `01` | `7E0`→`7E8` | celsius | ?–2008 | `COROLLA_INTAKE_AIR_V3` |
| Intake air | 21 | LocalId `01` | `7E0`→`7E8` | celsius | 2026–2020 | `COROLLA_INTAKE_AIR` |
| Intake air temperature_7e2 | 21 | LocalId `01` | `7E2`→`7EA` | celsius | all | `COROLLA_IAT_7E2` |
| Manifold absolute pressure | 21 | LocalId `01` | `7E0`→`7E8` | kilopascal | ?–2008 | `COROLLA_MAP_V3` |
| Manifold absolute pressure | 21 | LocalId `01` | `7E0`→`7E8` | kilopascal | 2018–2010 | `COROLLA_MAP_V2` |
| Manifold absolute pressure | 21 | LocalId `01` | `7E0`→`7E8` | kilopascal | 2026–2020 | `COROLLA_MAP` |
| Manifold air pressure_7e2 | 21 | LocalId `01` | `7E2`→`7EA` | kilopascal | all | `COROLLA_MANIFOLD_AIR_P_7E2` |
| Mass air flow | 21 | LocalId `01` | `7E0`→`7E8` | gramsPerSecond | ?–2008 | `COROLLA_MAF_V3` |
| Mass air flow | 21 | LocalId `01` | `7E0`→`7E8` | gramsPerSecond | 2018–2010 | `COROLLA_MAF_V2` |
| Mass air flow | 21 | LocalId `01` | `7E0`→`7E8` | gramsPerSecond | 2026–2020 | `COROLLA_MAF` |
| Throttle motor DUTY | 21 | LocalId `01` | `7E0`→`7E8` | percent | ?–2008 | `COROLLA_THROTTLE_MOTOR_DUTY_V3` |
| Throttle motor DUTY | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2018–2010 | `COROLLA_THROTTLE_MOTOR_DUTY_V2` |
| Throttle motor DUTY | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2026–2020 | `COROLLA_THROTTLE_MOTOR_DUTY` |
| Throttle position | 21 | LocalId `01` | `7E2`→`7EA` | percent | all | `COROLLA_THROTTLE_POS` |
| Throttle sensor position | 21 | LocalId `01` | `7E0`→`7E8` | percent | ?–2008 | `COROLLA_THROTTLE_SENSOR_POSITION_V3` |
| Throttle sensor position | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2018–2010 | `COROLLA_THROTTLE_SENSOR_POSITION_V2` |
| Throttle sensor position | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2026–2020 | `COROLLA_THROTTLE_SENSOR_POSITION` |
| Throttle sensor volt %, 1 | 21 | LocalId `01` | `7E0`→`7E8` | percent | ?–2008 | `COROLLA_THROTTLE_SENSOR_VOLT_V3` |
| Throttle sensor volt %, 1 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2018–2010 | `COROLLA_THROTTLE_SENSOR_VOLT_V2` |
| Throttle sensor volt %, 1 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2026–2020 | `COROLLA_THROTTLE_SENSOR_VOLT` |
| Throttle sensor volt %, 2 | 21 | LocalId `01` | `7E0`→`7E8` | percent | ?–2008 | `COROLLA_THROTTL_SENSOR_2_VOLT_V3` |
| Throttle sensor volt %, 2 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2018–2010 | `COROLLA_THROTTL_SENSOR_2_VOLT_V2` |
| Throttle sensor volt %, 2 | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2026–2020 | `COROLLA_THROTTL_SENSOR_2_VOLT` |
| Time after DTC cleared | 21 | LocalId `01` | `7E0`→`7E8` | minutes | ?–2008 | `COROLLA_TIME_AFTER_DTC_CLEARED_V3` |
| Time after DTC cleared | 21 | LocalId `01` | `7E0`→`7E8` | minutes | 2018–2010 | `COROLLA_TIME_AFTER_DTC_CLEARED_V2` |
| Time after DTC cleared | 21 | LocalId `01` | `7E0`→`7E8` | minutes | 2026–2020 | `COROLLA_TIME_AFTER_DTC_CLEARED` |
| Vehicle load | 21 | LocalId `01` | `7E0`→`7E8` | percent | ?–2008 | `COROLLA_VEHICLE_LOAD_V3` |
| Vehicle load | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2018–2010 | `COROLLA_VEHICLE_LOAD_V2` |
| Vehicle load | 21 | LocalId `01` | `7E0`→`7E8` | percent | 2026–2020 | `COROLLA_VEHICLE_LOAD` |
| Warm-up cycle cleared DTC | 21 | LocalId `01` | `7E0`→`7E8` | scalar | ?–2008 | `COROLLA_WARMUP_CYCLE_CLEARED_DTC_V3` |
| Warm-up cycle cleared DTC | 21 | LocalId `01` | `7E0`→`7E8` | scalar | 2018–2010 | `COROLLA_WARMUP_CYCLE_CLEARED_DTC_V2` |
| Warm-up cycle cleared DTC | 21 | LocalId `01` | `7E0`→`7E8` | scalar | 2026–2020 | `COROLLA_WARMUP_CYCLE_CLEARED_DTC` |
| EVAP purge duty | 21 | LocalId `03` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_EVAP_PURGE_DUTY` |
| Ignition advance | 21 | LocalId `03` | `7E0`→`7E8` | degrees | 2026–2008 | `COROLLA_IGN_ADVANCE` |
| Long FT B1S1 | 21 | LocalId `03` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_LONG_FT_B1S1` |
| Short FT B1S1 | 21 | LocalId `03` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_SHORT_FT_B1S1` |
| AF lambda, bank 1 sensor 1 | 21 | LocalId `04` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_AF_LAMBDA_B1S1` |
| Air fuel sensor current, bank 1 sensor 1 | 21 | LocalId `04` | `7E0`→`7E8` | milliamps | 2026–2008 | `COROLLA_AFS_CURRENT_B1S1` |
| O2S, bank 1 sensor 2 | 21 | LocalId `04` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_O2S_B1S2` |
| Catalyst temperature B1S1 | 21 | LocalId `05` | `7E0`→`7E8` | celsius | 2026–2008 | `COROLLA_CATALYST_T_B1S1` |
| Catalyst temperature B1S2 | 21 | LocalId `05` | `7E0`→`7E8` | celsius | 2026–2008 | `COROLLA_CATALYST_T_B1S2` |
| Long-term fuel trim, bank 1 | 21 | LocalId `07` | `7E0`→`7E8` | percent | 2010–2008 | `COROLLA_LTFT1_21` |
| Vehicle speed | 21 | LocalId `0D` | `7E0`→`7E8` | kilometersPerHour | 2010–2008 | `COROLLA_VSS_21` |
| Ignition advance | 21 | LocalId `0E` | `7E0`→`7E8` | degrees | 2010–2008 | `COROLLA_SPARKADV_21` |
| Intake air temperature | 21 | LocalId `0F` | `7E0`→`7E8` | celsius | 2023–2008 | `COROLLA_IAT_21` |
| Mass air flow | 21 | LocalId `10` | `7E0`→`7E8` | gramsPerSecond | 2026–2008 | `COROLLA_MAF_21` |
| Throttle position | 21 | LocalId `11` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_THROTTLE_21` |
| Oxygen sensor voltage, bank 1 sensor 1 | 21 | LocalId `14` | `7E0`→`7E8` | volts | 2026–2019 | `COROLLA_O2S11_V` |
| Cancel switch | 21 | LocalId `21` | `7E2`→`7EA` | offon | all | `COROLLA_CANCEL_SWITCH` |
| Cruise control | 21 | LocalId `21` | `7E2`→`7EA` | offon | all | `COROLLA_CRUISE_CTRL` |
| Cruise control remembered vehicle speed | 21 | LocalId `21` | `7E2`→`7EA` | kilometersPerHour | all | `COROLLA_CCS_MEM_VEH_SPD` |
| Cruise control vehicle speed | 21 | LocalId `21` | `7E2`→`7EA` | kilometersPerHour | all | `COROLLA_CCS_VEH_SPD` |
| Cruise operation status | 21 | LocalId `21` | `7E2`→`7EA` | offon | all | `COROLLA_CRUISE_OPERATION` |
| Cruise resume and accelerate switch | 21 | LocalId `21` | `7E2`→`7EA` | offon | all | `COROLLA_RES_ACC_SWITCH` |
| SET/COAST switch | 21 | LocalId `21` | `7E2`→`7EA` | offon | all | `COROLLA_SET_COAST_SWITCH` |
| Engine coolant temperature | 21 | LocalId `23` | `7C0`→`7C8` | celsius | 2018–2008 | `COROLLA_ECT_7C0` |
| Engine coolant temperature | 21 | LocalId `26` | `7C4`→`7CC` | celsius | 2026–2008 | `COROLLA_ECT` |
| Evaporative purge duty | 21 | LocalId `2E` | `7E0`→`7E8` | percent | 2010–2008 | `COROLLA_EVAP_PURGE_DUTY_7E0` |
| Valvematic current angle | 21 | LocalId `31` | `7E0`→`7E8` | degrees | 2023–2008 | `COROLLA_VALVEMATIC_CURRENT` |
| Closed throttle position switch on | 21 | LocalId `37` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_CLOSED_THROTTLE_POS_ON` |
| Dist battery cable disconnect | 21 | LocalId `37` | `7E0`→`7E8` | kilometers | 2026–2010 | `COROLLA_DIST_BATT_CABLE` |
| Evaporative purge flow | 21 | LocalId `37` | `7E0`→`7E8` | percent | 2026–2010 | `COROLLA_EVAP_PURGE_FLOW` |
| Fuel cut TAU on | 21 | LocalId `37` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_FC_TAU_ON` |
| IG OFF elapsed time | 21 | LocalId `37` | `7E0`→`7E8` | minutes | 2026–2010 | `COROLLA_IG_OFF_ELAPSED_TIME` |
| Immobilizer communication on | 21 | LocalId `37` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_IMMOBILIZER_ON` |
| Initial engine coolant temperature | 21 | LocalId `37` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_INITIAL_ECT` |
| Initial intake air temperature | 21 | LocalId `37` | `7E0`→`7E8` | celsius | 2026–2010 | `COROLLA_INITIAL_IAT` |
| Knock adjust | 21 | LocalId `37` | `7E0`→`7E8` | degrees | 2026–2010 | `COROLLA_KNOCK_ADJUST_7E0` |
| Knock correct learn value | 21 | LocalId `37` | `7E0`→`7E8` | degrees | 2026–2010 | `COROLLA_KNOCK_CORRECT_LEARN` |
| Knock feedback | 21 | LocalId `37` | `7E0`→`7E8` | degrees | 2026–2010 | `COROLLA_KNOCK_FEEDBACK_7E0` |
| Accessory relay on | 21 | LocalId `39` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_ACC_RELAY_ON` |
| Acoustic control induction system vacuum switching valve on | 21 | LocalId `39` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_ACIS_VSV_ON` |
| Electric fan motor on | 21 | LocalId `39` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_ELEC_FAN_MOTOR_ON` |
| Evaporative purge vacuum switching valve on | 21 | LocalId `39` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_EVAP_PURGE_VSV_ON` |
| Starter relay on | 21 | LocalId `39` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_STARTER_RELAY_ON` |
| Variable valve timing control status 1 on | 21 | LocalId `39` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_VARIABLE_VLV_TIM_1_ON` |
| A/F heater duty bank 1 sensor 1 | 21 | LocalId `3A` | `7E0`→`7E8` | percent | 2026–2010 | `COROLLA_F_HEATER_DUTY_B1S1` |
| O2 heater b1s2_active | 21 | LocalId `3A` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_O2_HEATER_B1S2` |
| O2 heater current val bank 1 sensor 2 | 21 | LocalId `3A` | `7E0`→`7E8` | amps | 2026–2010 | `COROLLA_O2_HEATER_CURR_VAL` |
| Purge cut vacuum switching valve duty | 21 | LocalId `3A` | `7E0`→`7E8` | percent | 2026–2010 | `COROLLA_PURGE_CUT_VSV_DUTY` |
| Valvematic, target angle | 21 | LocalId `3A` | `7E0`→`7E8` | degrees | 2026–2010 | `COROLLA_VALVEMATIC_TGT_ANG` |
| Injection duration for cylinder 1 | 21 | LocalId `3C` | `7E0`→`7E8` | milliseconds | 2026–2008 | `COROLLA_INJ_DUR_CYL_1` |
| Injection volume per 10 injections, cylinder 1 | 21 | LocalId `3C` | `7E0`→`7E8` | liters | 2026–2008 | `COROLLA_INJ_VOL_CYL_1` |
| Total fuel trim, bank 1 | 21 | LocalId `3C` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_TOT_FT_1` |
| Catalyst temperature bank 1 sensor 2 | 21 | LocalId `3E` | `7E0`→`7E8` | celsius | 2023–2008 | `COROLLA_CAT_T_B1S2` |
| Actuator power supply on | 21 | LocalId `41` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_ACTUATOR_POWER_SUP_ON` |
| Air mix servo target pulse, driver | 21 | LocalId `41` | `7C4`→`7CC` | scalar | 2026–2013 | `COROLLA_AIR_MIX_SERVO_TARG_D` |
| Air mix servo, actual pulse, d | 21 | LocalId `41` | `7C4`→`7CC` | scalar | 2026–2013 | `COROLLA_AIR_MIX_SERVO_ACT_D` |
| Engine rev, sensor | 21 | LocalId `41` | `7E2`→`7EA` | rpm | 2023–2021 | `COROLLA_ENG_REV_SENS` |
| Open side malfunction on | 21 | LocalId `41` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_OPEN_SIDE_ON` |
| Park position switch terminal voltage | 21 | LocalId `41` | `7E2`→`7EA` | volts | 2023–2021 | `COROLLA_P_POS_SW_TERMINAL` |
| System guard on | 21 | LocalId `41` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_SYSTEM_GUARD_ON` |
| Throttle fully close learn | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_THROTTLE_FULLY_CLOSE` |
| Throttle idle position on | 21 | LocalId `41` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_THROTTLE_IDLE_POS_ON` |
| Throttle motor current | 21 | LocalId `41` | `7E0`→`7E8` | amps | 2026–2008 | `COROLLA_THROTTLE_MOTOR` |
| Throttle motor duty, close | 21 | LocalId `41` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_THROTTLE_MOTOR_DUTY_CLOSE` |
| Throttle motor duty, open | 21 | LocalId `41` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_THROTTLE_MOTOR_DUTY_OPEN` |
| Throttle position command | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_THROTTLE_POS_COMMAND` |
| Throttle position, number 1 | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_THROTTLE_POS_NUMBER_1` |
| Throttle position, number 2 | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_THROTTLE_POS_NUMBER_2` |
| Throttle require position | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_THROTTLE_REQUIRE_POS` |
| Throttle sensor open position 1 | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_THROTTLE_SENS_OPEN_1` |
| Throttle sensor open position 2 | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_THROTTLE_SENS_OPEN_2` |
| Alt voltage - active test | 21 | LocalId `42` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_ALT_VOL_ACTIVE_TEST` |
| Alt voltage - non active test | 21 | LocalId `42` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_ALT_VOL_NON_ACTIVE` |
| Alternator output duty | 21 | LocalId `42` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_ALTERNATOR_OUTPUT` |
| Variable valve timing aim angle 1 | 21 | LocalId `44` | `7E0`→`7E8` | percent | 2026–? | `COROLLA_VARIABLE_VLV_TIM_AIM_1` |
| Variable valve timing aim angle 1, raw count | 21 | LocalId `44` | `7E0`→`7E8` | scalar | 2010–2008 | `COROLLA_VARIABLE_VLV_TIM_AIM_1_RAW` |
| Variable valve timing change angle 1 | 21 | LocalId `44` | `7E0`→`7E8` | degrees | 2026–? | `COROLLA_VARIABLE_VLV_TIM_1` |
| Variable valve timing oil control valve duty 1 | 21 | LocalId `44` | `7E0`→`7E8` | percent | 2026–? | `COROLLA_VARIABLE_VLV_TIM_OIL_1` |
| Misfire RPM | 21 | LocalId `45` | `7E0`→`7E8` | rpm | 2026–2008 | `COROLLA_MISFIRE_RPM_V2` |
| Exhaust gas recirculation step position | 21 | LocalId `47` | `7E0`→`7E8` | scalar | 2023–2008 | `COROLLA_EGR_STEP_POSITION` |
| Actual engine torque | 21 | LocalId `49` | `7E0`→`7E8` | newtonMeters | 2023–2008 | `COROLLA_ACT_ENG_TQ` |
| Engine independent | 21 | LocalId `49` | `7E0`→`7E8` | offon | 2023–2008 | `COROLLA_ENG_INDEPENDENT` |
| Engine independent control | 21 | LocalId `49` | `7E0`→`7E8` | offon | 2023–2008 | `COROLLA_ENG_INDEPENDENT_CTRL` |
| Engine run time, up to 255 sec. only | 21 | LocalId `49` | `7E0`→`7E8` | seconds | 2023–2008 | `COROLLA_ENG_RUN_TIME_UP_255` |
| Fuel cut for engine stop request | 21 | LocalId `49` | `7E0`→`7E8` | offon | 2023–2008 | `COROLLA_F_C_ENG_STOP_REQ` |
| Idle speed control learning | 21 | LocalId `49` | `7E0`→`7E8` | offon | 2023–2008 | `COROLLA_IDLE_SPD_CTRL` |
| Idle speed control learning value, l/s | 21 | LocalId `49` | `7E0`→`7E8` | scalar | 2023–2008 | `COROLLA_IDLE_SPD_CTRL_L_S` |
| Judge time engine ignition | 21 | LocalId `49` | `7E0`→`7E8` | seconds | 2023–2008 | `COROLLA_JUDGE_TIME_ENG_IGN` |
| Judge time engine output | 21 | LocalId `49` | `7E0`→`7E8` | seconds | 2023–2008 | `COROLLA_JUDGE_TIME_ENG` |
| Racing operation | 21 | LocalId `49` | `7E0`→`7E8` | offon | 2023–2008 | `COROLLA_RACING_OPERATION` |
| Request engine run time | 21 | LocalId `49` | `7E0`→`7E8` | seconds | 2023–2008 | `COROLLA_REQ_ENG_RUN_TIME` |
| Request warm-up | 21 | LocalId `49` | `7E0`→`7E8` | offon | 2023–2008 | `COROLLA_REQ_WARM_UP` |
| Requested engine torque | 21 | LocalId `49` | `7E0`→`7E8` | scalar | 2023–2008 | `COROLLA_REQ_ENG_TQ` |
| Evaporator target temperature | 21 | LocalId `4C` | `7C4`→`7CC` | scalar | 2026–2011 | `COROLLA_EVAPORATOR_TARGET_TEMP` |
| Engine oil temperature | 21 | LocalId `51` | `7E0`→`7E8` | celsius | 2026–2010 | `COROLLA_EOT` |
| Variable valve timing oil temperature | 21 | LocalId `51` | `7E0`→`7E8` | celsius | 2026–2010 | `COROLLA_VVTOT` |
| Engine stall control FB flow | 21 | LocalId `52` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_ENG_STALL_CTRL_FB` |
| Idle spark advance control 1 | 21 | LocalId `52` | `7E0`→`7E8` | degrees | 2026–2010 | `COROLLA_IDLE_SPARK_ADVN_CTRL_1` |
| Idle spark advance control 2 | 21 | LocalId `52` | `7E0`→`7E8` | degrees | 2026–2010 | `COROLLA_IDLE_SPARK_ADVN_CTRL_2` |
| Idle spark advance control 3 | 21 | LocalId `52` | `7E0`→`7E8` | degrees | 2026–2010 | `COROLLA_IDLE_SPARK_ADVN_CTRL_3` |
| Idle spark advance control 4 | 21 | LocalId `52` | `7E0`→`7E8` | degrees | 2026–2010 | `COROLLA_IDLE_SPARK_ADVN_CTRL_4` |
| Regulator pressure | 21 | LocalId `53` | `7C4`→`7CC` | kilopascal | 2026–2008 | `COROLLA_REGULATOR_P` |
| MG1 revolution | 21 | LocalId `61` | `7E2`→`7EA` | rpm | all | `COROLLA_MG1_REVOLUTION` |
| MG1 temperature | 21 | LocalId `61` | `7E2`→`7EA` | celsius | all | `COROLLA_MG1_T` |
| MG1 temperature at ignition on | 21 | LocalId `61` | `7E2`→`7EA` | celsius | all | `COROLLA_MG1_T_AFTER_IG_ON` |
| MG1 temperature max | 21 | LocalId `61` | `7E2`→`7EA` | celsius | all | `COROLLA_MG1_T_MAX` |
| MG2 revolution | 21 | LocalId `62` | `7E2`→`7EA` | rpm | all | `COROLLA_MG2_REVOLUTION` |
| MG2 temperature | 21 | LocalId `62` | `7E2`→`7EA` | celsius | all | `COROLLA_MG2_T` |
| MG2 temperature at ignition on | 21 | LocalId `62` | `7E2`→`7EA` | celsius | all | `COROLLA_MG2_T_AFTER_IG_ON` |
| MG2 temperature max | 21 | LocalId `62` | `7E2`→`7EA` | celsius | all | `COROLLA_MG2_T_MAX` |
| MG1 control mode, pwm=0,variable pwm=1,rectangular wave=2 | 21 | LocalId `67` | `7E2`→`7EA` | scalar | all | `COROLLA_MG1_CTRL_MODE_PWM_0_1_2` |
| MG1 torque | 21 | LocalId `67` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_MG1_TQ_7E2` |
| MG1 torque execution value | 21 | LocalId `67` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_MG1_TQ_EXECUTION` |
| MG2 control mode, pwm=0,variable pwm=1,rectangular wave=2 | 21 | LocalId `68` | `7E2`→`7EA` | scalar | all | `COROLLA_MG2_CTRL_MODE_PWM_0_1_2` |
| MG2 torque | 21 | LocalId `68` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_MG2_TQ_7E2` |
| MG2 torque execution value | 21 | LocalId `68` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_MG2_TQ_EXECUTION` |
| Inverter MG1 temperature | 21 | LocalId `70` | `7E2`→`7EA` | celsius | all | `COROLLA_INVERTER_MG1_T` |
| Inverter MG1 temperature at ignition on | 21 | LocalId `70` | `7E2`→`7EA` | celsius | all | `COROLLA_INVERTER_MG1_T_AFTER_ON` |
| Inverter MG1 temperature max | 21 | LocalId `70` | `7E2`→`7EA` | celsius | all | `COROLLA_INVERTER_MG1_T_MAX` |
| MG1 gate status | 21 | LocalId `70` | `7E2`→`7EA` | offon | all | `COROLLA_MG1_GATE_STAT` |
| Inverter MG2 temperature | 21 | LocalId `71` | `7E2`→`7EA` | celsius | all | `COROLLA_INVERTER_MG2_T` |
| Inverter MG2 temperature at ignition on | 21 | LocalId `71` | `7E2`→`7EA` | celsius | all | `COROLLA_INVERTER_MG2_T_AFTER_ON` |
| Inverter MG2 temperature max | 21 | LocalId `71` | `7E2`→`7EA` | celsius | all | `COROLLA_INVERTER_MG2_T_MAX` |
| MG2 gate status | 21 | LocalId `71` | `7E2`→`7EA` | offon | all | `COROLLA_MG2_GATE_STAT` |
| A/C gate status | 21 | LocalId `75` | `7E2`→`7EA` | offon | all | `COROLLA_AIRCON_GATE_STAT` |
| Inverter coolant temperature | 21 | LocalId `75` | `7E2`→`7EA` | scalar | all | `COROLLA_INVERTER_ECT` |
| Inverter water pump revolution | 21 | LocalId `75` | `7E2`→`7EA` | rpm | all | `COROLLA_INVERTER_WATER_PMP_REVOLUTION` |
| Water pump running | 21 | LocalId `75` | `7E2`→`7EA` | offon | all | `COROLLA_WATER_PMP_RUNNING` |
| MG1 inverter fail | 21 | LocalId `78` | `7E2`→`7EA` | offon | all | `COROLLA_MG1_INVERTER_FAIL` |
| MG1 inverter shutdown | 21 | LocalId `78` | `7E2`→`7EA` | offon | all | `COROLLA_MG1_INVERTER` |
| MG2 inverter fail | 21 | LocalId `78` | `7E2`→`7EA` | offon | all | `COROLLA_MG2_INVERTER_FAIL` |
| MG2 inverter shutdown | 21 | LocalId `78` | `7E2`→`7EA` | offon | all | `COROLLA_MG2_INVERTER` |
| DC/DC converter, target pulse duty | 21 | LocalId `79` | `7E2`→`7EA` | percent | all | `COROLLA_DCDC_CNV_TGT_DUTY` |
| Water pump run control duty | 21 | LocalId `79` | `7E2`→`7EA` | percent | all | `COROLLA_WATER_PMP_RUN_CTRL` |
| MG1 carrier frequency | 21 | LocalId `7C` | `7E2`→`7EA` | hertz | all | `COROLLA_MG1_CARRIER` |
| MG2 carrier frequency | 21 | LocalId `7C` | `7E2`→`7EA` | hertz | all | `COROLLA_MG2_CARRIER` |
| Air conditioning consumption power, w | 21 | LocalId `7D` | `7E2`→`7EA` | scalar | all | `COROLLA_AC_CONS_POWER_W` |
| Boost ratio | 21 | LocalId `7D` | `7E2`→`7EA` | percent | all | `COROLLA_BOOST_RAT` |
| Input shaft speed | 21 | LocalId `81` | `7E0`→`7E8` | rpm | 2026–2010 | `COROLLA_SPD_NIN` |
| Output shaft speed | 21 | LocalId `81` | `7E0`→`7E8` | rpm | 2026–2010 | `COROLLA_SPD_NOUT` |
| Turbine speed | 21 | LocalId `81` | `7E0`→`7E8` | rpm | 2026–2010 | `COROLLA_SPD_NT` |
| G sensor calibration, complete | 21 | LocalId `83` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_G_SENS_CALIBRATION` |
| G sensor learning value | 21 | LocalId `83` | `7E0`→`7E8` | volts | 2026–2010 | `COROLLA_G_SENS_LEARNING` |
| Battery temperature TB1 | 21 | LocalId `87` | `7E2`→`7EA` | celsius | all | `COROLLA_T_BATT_TB1` |
| Battery temperature TB2 | 21 | LocalId `87` | `7E2`→`7EA` | celsius | all | `COROLLA_T_BATT_TB2` |
| Battery temperature TB3 | 21 | LocalId `87` | `7E2`→`7EA` | celsius | all | `COROLLA_T_BATT_TB3` |
| Power resource current | 21 | LocalId `8A` | `7E2`→`7EA` | amps | all | `COROLLA_POWER_RESOURCE_IB` |
| Cooling fan 0 | 21 | LocalId `8E` | `7E2`→`7EA` | percent | all | `COROLLA_COOLING_FAN_0` |
| Cooling fan relay status | 21 | LocalId `8E` | `7E2`→`7EA` | offon | all | `COROLLA_COOLING_FAN_RELAY` |
| Accumulated time of DC inhibit | 21 | LocalId `92` | `7E2`→`7EA` | scalar | all | `COROLLA_ACCUMULATED_TIME_DC` |
| Accumulated time of hot temperature | 21 | LocalId `92` | `7E2`→`7EA` | scalar | all | `COROLLA_ACCUMULATED_TIME_HOT_T` |
| Internal resistance R01 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R01` |
| Internal resistance R02 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R02` |
| Internal resistance R03 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R03` |
| Internal resistance R04 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R04` |
| Internal resistance R05 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R05` |
| Internal resistance R06 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R06` |
| Internal resistance R07 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R07` |
| Internal resistance R08 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R08` |
| Internal resistance R09 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R09` |
| Internal resistance R10 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R10` |
| Internal resistance R11 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R11` |
| Internal resistance R12 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R12` |
| Internal resistance R13 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R13` |
| Internal resistance R14 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R14` |
| Internal resistance R15 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R15` |
| Internal resistance R16 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R16` |
| Internal resistance R17 | 21 | LocalId `95` | `7E2`→`7EA` | ohms | all | `COROLLA_INTERNAL_RES_R17` |
| Battery pack current | 21 | LocalId `98` | `7E2`→`7EA` | milliamps | all | `COROLLA_BATT_PACK_CURRENT` |
| Cooling fan mode 1 | 21 | LocalId `9B` | `7E2`→`7EA` | scalar | all | `COROLLA_COOLING_FAN_MODE_1` |
| Short circuit wave highest value | 21 | LocalId `9B` | `7E2`→`7EA` | volts | all | `COROLLA_SHORT_CIRCUIT_WAVE` |
| Standby blower request status | 21 | LocalId `9B` | `7E2`→`7EA` | offon | all | `COROLLA_STANDBY_BLOWER_REQ` |
| Glass temperature | 21 | LocalId `AF` | `7C4`→`7CC` | fahrenheit | all | `COROLLA_GLASS_T` |
| Glass humidity | 21 | LocalId `B1` | `7C4`→`7CC` | percent | all | `COROLLA_GLASS_HUMIDITY` |
| Knock adjust | 21 | LocalId `B2` | `7E0`→`7E8` | degrees | 2026–2008 | `COROLLA_KNOCK_ADJUST` |
| Knock feedback | 21 | LocalId `B2` | `7E0`→`7E8` | degrees | 2026–2008 | `COROLLA_KNOCK_FEEDBACK` |
| Transmission output shaft speed | 21 | LocalId `BD` | `7E0`→`7E8` | rpm | 2023–2020 | `COROLLA_TRANS_OUT_RPM` |
| Accumulator open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_ACCUMULATOR_OPEN` |
| Continuously variable transmission oil pressure | 21 | LocalId `BE` | `7E0`→`7E8` | kilopascal | 2023–2020 | `COROLLA_CVT_OIL_P` |
| HV communication open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_HV_COMMUNICATION_OPEN` |
| Master cylinder open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_MASTER_CYLINDER_OPEN` |
| Stroke open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_STROKE_OPEN` |
| Cylinder number | 21 | LocalId `C1` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_CYLINDER_NUMBER` |
| Destination | 21 | LocalId `C1` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_DESTINATION` |
| Destination code | 21 | LocalId `C1` | `7E2`→`7EA` | scalar | all | `COROLLA_DESTINATION_AMERICA_65` |
| Engine code, P410, raw count | 21 | LocalId `C1` | `7E2`→`7EA` | scalar | all | `COROLLA_ENG_CODE_P410_RAW` |
| Model code_7e2, raw count | 21 | LocalId `C1` | `7E2`→`7EA` | scalar | all | `COROLLA_MODEL_CODE_7E2_RAW` |
| Model year | 21 | LocalId `C1` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_MODEL_YEAR` |
| Engine control module code, raw count | 21 | LocalId `C2` | `7E2`→`7EA` | scalar | all | `COROLLA_ENG_CTRL_MODULE_CODE` |
| Drive condition | 21 | LocalId `C3` | `7E2`→`7EA` | scalar | all | `COROLLA_DRIVE_COND` |
| Engine speed | 21 | LocalId `C3` | `7E2`→`7EA` | rpm | all | `COROLLA_ENG_RPM` |
| Motor generator 1 inverter temperature | 21 | LocalId `C3` | `7E2`→`7EA` | celsius | all | `COROLLA_MG1_INV_T` |
| Motor generator 1 speed | 21 | LocalId `C3` | `7E2`→`7EA` | rpm | all | `COROLLA_MG1_RPM` |
| Motor generator 1 torque | 21 | LocalId `C3` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_MG1_TQ` |
| Motor generator 2 inverter temperature | 21 | LocalId `C3` | `7E2`→`7EA` | celsius | all | `COROLLA_MG2_INV_T` |
| Motor generator 2 speed | 21 | LocalId `C3` | `7E2`→`7EA` | rpm | all | `COROLLA_MG2_RPM` |
| Motor generator 2 torque | 21 | LocalId `C3` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_MG2_TQ` |
| Motor temperature 1 | 21 | LocalId `C3` | `7E2`→`7EA` | celsius | all | `COROLLA_MOTOR_T_1` |
| Motor temperature 2 | 21 | LocalId `C3` | `7E2`→`7EA` | celsius | all | `COROLLA_MOTOR_T_2` |
| Power request | 21 | LocalId `C3` | `7E2`→`7EA` | watts | all | `COROLLA_PWR_REQ` |
| Target engine speed | 21 | LocalId `C3` | `7E2`→`7EA` | rpm | all | `COROLLA_ENG_RPM_TGT` |
| Check mode | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_CHECK_MODE` |
| Crank position | 21 | LocalId `C4` | `7E2`→`7EA` | degrees | all | `COROLLA_CRANK_POS` |
| Driving pattern 1 | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_DRIVE_PATTERN_1` |
| Driving pattern 2 | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_DRIVE_PATTERN_2` |
| Driving pattern 3 | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_DRIVE_PATTERN_3` |
| Engine idle requested | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_IDLE_REQ` |
| Engine stop inhibit requested | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_STOP_INHIBIT_REQ` |
| Engine stop requested | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_STOP_REQ` |
| Engine warm-up requested | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_WARMUP_REQ` |
| Loading condition | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_LOADING` |
| Motor generator 1 inverter gate | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_MG1_GATE` |
| Motor generator 1 torque executed | 21 | LocalId `C4` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_MG1_TQ_EXEC` |
| Motor generator 2 inverter gate | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_MG2_GATE` |
| Motor generator 2 torque executed | 21 | LocalId `C4` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_MG2_TQ_EXEC` |
| ICE, actual torque | 21 | LocalId `CD` | `7E0`→`7E8` | newtonMeters | all | `COROLLA_ICE_ACT_TQ` |
| Battery pack, current value | 21 | LocalId `CE` | `7E2`→`7EA` | scalar | all | `COROLLA_BATT_PACK_CUR_VAL` |
| Temperature of battery 1 | 21 | LocalId `CF` | `7E2`→`7EA` | celsius | all | `COROLLA_TEMPERATURE_OF_BATT_TB1` |
| Temperature of battery 2 | 21 | LocalId `CF` | `7E2`→`7EA` | celsius | all | `COROLLA_TEMPERATURE_OF_BATT_TB2` |
| Temperature of battery 3 | 21 | LocalId `CF` | `7E2`→`7EA` | celsius | all | `COROLLA_TEMPERATURE_OF_BATT_TB3` |
| Temperature of battery 4 | 21 | LocalId `CF` | `7E2`→`7EA` | celsius | all | `COROLLA_TEMPERATURE_OF_BATT_TB4` |
| Temperature of battery 5 | 21 | LocalId `CF` | `7E2`→`7EA` | celsius | all | `COROLLA_TEMPERATURE_OF_BATT_TB5` |
| Temperature of battery 6 | 21 | LocalId `CF` | `7E2`→`7EA` | celsius | all | `COROLLA_TEMPERATURE_OF_BATT_TB6` |
| Temperature of battery 7 | 21 | LocalId `CF` | `7E2`→`7EA` | celsius | all | `COROLLA_TEMPERATURE_OF_BATT_TB7` |
| Temperature of battery 8 | 21 | LocalId `CF` | `7E2`→`7EA` | celsius | all | `COROLLA_TEMPERATURE_OF_BATT_TB8` |
| Internal resistance 1 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R01` |
| Internal resistance 10 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R10` |
| Internal resistance 11 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R11` |
| Internal resistance 12 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R12` |
| Internal resistance 13 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R13` |
| Internal resistance 14 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R14` |
| Internal resistance 15 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R15` |
| Internal resistance 2 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R02` |
| Internal resistance 3 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R03` |
| Internal resistance 4 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R04` |
| Internal resistance 5 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R05` |
| Internal resistance 6 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R06` |
| Internal resistance 7 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R07` |
| Internal resistance 8 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R08` |
| Internal resistance 9 | 21 | LocalId `D0` | `7E2`→`7EA` | megaohms | all | `COROLLA_INTERNAL_RESISTANCE_R09` |
| Cruise control on | 21 | LocalId `D3` | `7E0`→`7E8` | offon | 2010–2008 | `COROLLA_CRUISE_CTRL_ON` |
| Continuously variable transmission learning complete | 21 | LocalId `DD` | `7E0`→`7E8` | yesno | all | `COROLLA_CVT_LEARNED` |
| Codes, include history | 21 | LocalId `E1` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_CODES_INCLUDE` |
| Number of current code | 21 | LocalId `E1` | `7E2`→`7EA` | scalar | all | `COROLLA_NUM_CURRENT_CODE` |
| Number of history code | 21 | LocalId `E1` | `7E2`→`7EA` | scalar | all | `COROLLA_NUM_HISTORY_CODE` |
| A/F test results 1, incomplete | 21 | LocalId `E3` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_F_TEST_RESULTS_1` |
| Check mode on | 21 | LocalId `E3` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_CHECK_MODE_ON` |
| Misfire test result, incomplete | 21 | LocalId `E3` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_MIS_TEST_RESULT` |
| OXS1, A/FS2 test result, incomplete | 21 | LocalId `E3` | `7E0`→`7E8` | offon | 2026–2008 | `COROLLA_OXS1_FS2_TEST_RESULT` |
| Vehicle speed sensor test result, incomplete | 21 | LocalId `E3` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_SPD_TEST_RESULT` |
| Injector pulse width | 21 | LocalId `E4` | `7E0`→`7E8` | milliseconds | all | `COROLLA_INJ_PW` |
| Air conditioning compressor | 21 | LocalId `E6` | `7E0`→`7E8` | offon | 2010–2008 | `COROLLA_AC_COMP` |
| Idle control | 21 | LocalId `E6` | `7E0`→`7E8` | offon | 2010–2008 | `COROLLA_IDLE_CTRL` |
| Exhaust gas recirculation valve step | 21 | LocalId `E7` | `7E0`→`7E8` | scalar | 2010–2008 | `COROLLA_EGR_STEP` |
| Exhaust gas recirculation temperature | 21 | LocalId `ED` | `7E0`→`7E8` | celsius | all | `COROLLA_EGR_T` |
| Injector pulse width | 21 | LocalId `F3` | `7E0`→`7E8` | milliseconds | 2023–2008 | `COROLLA_INJ_WIDTH` |
| Key cycle | 22 | DID `0102` | `7D2`→`7DA` | scalar | 2023–2021 | `COROLLA_KEY_CYCLE` |
| Real engine torque | 22 | DID `1009` | `7B1`→`7B9` | newtonMeters | all | `COROLLA_REAL_ENG_TQ` |
| Steering angle | 22 | DID `1009` | `7B1`→`7B9` | degrees | all | `COROLLA_STEER_ANG` |
| Injection volume | 22 | DID `1017` | `700`→`708` | liters | 2027–2019 | `COROLLA_INJ_VOL` |
| Injector port | 22 | DID `1018` | `700`→`708` | milliseconds | 2027–2019 | `COROLLA_INJECTOR_PORT` |
| Injection | 22 | DID `1019` | `700`→`708` |  | 2027–2019 | `COROLLA_INJECTION` |
| A/F ratio learned high, bank 1 | 22 | DID `102A` | `700`→`708` | percent | 2027–2019 | `COROLLA_A_F_RATIO_LEARNED_HIGH_BANK_1` |
| A/F ratio learned idle, bank 1 | 22 | DID `102A` | `700`→`708` | percent | 2027–2019 | `COROLLA_A_F_RATIO_LEARNED_IDLE_BANK_1` |
| A/F ratio learned low, bank 1 | 22 | DID `102A` | `700`→`708` | percent | 2027–2019 | `COROLLA_A_F_RATIO_LEARNED_LOW_BANK_1` |
| A/F ratio learned mid 1, bank 1 | 22 | DID `102A` | `700`→`708` | percent | 2027–2019 | `COROLLA_A_F_RATIO_LEARNED_MID_1_BANK_1` |
| A/F ratio learned mid 2, bank 1 | 22 | DID `102A` | `700`→`708` | percent | 2027–2019 | `COROLLA_A_F_RATIO_LEARNED_MID_2_BANK_1` |
| Front/rear motor torque ratio | 22 | DID `1039` | `7D2`→`7DA` | scalar | 2023–2021 | `COROLLA_FRONT_REAR_MOTOR_TQ` |
| Transaxle oil temperature | 22 | DID `1040` | `7D2`→`7DA` | celsius | 2023–2021 | `COROLLA_TRANSAXLE_OIL_T` |
| Engine coolant temperature, at ignition | 22 | DID `1041` | `700`→`708` | celsius | 2027–2019 | `COROLLA_ECT_IGN` |
| Engine coolant temperature, initial | 22 | DID `1041` | `700`→`708` | celsius | 2027–2019 | `COROLLA_ECT_INIT` |
| Electric water pump RPM | 22 | DID `1043` | `700`→`708` | rpm | 2027–2019 | `COROLLA_EWP_RPM` |
| Electric water pump target speed | 22 | DID `1043` | `700`→`708` | rpm | 2027–2019 | `COROLLA_EWP_TARGET_VSS` |
| Cooling fan duty ratio | 22 | DID `1046` | `700`→`708` | percent | 2027–2019 | `COROLLA_COOLING_FAN_DUTY_RATIO` |
| Knock correction, learned value | 22 | DID `105C` | `700`→`708` | scalar | 2027–2019 | `COROLLA_KNOCK_CORRECT_LEARNED_VALUE` |
| Knock feedback value | 22 | DID `105C` | `700`→`708` | scalar | 2027–2019 | `COROLLA_KNOCK_FEEDBACK_VALUE` |
| Internal temperature | 22 | DID `105E` | `700`→`708` | celsius | 2027–2019 | `COROLLA_ECU_INTERNAL_T` |
| Exhaust VVT oil control valve control duty | 22 | DID `1062` | `700`→`708` | percent | 2027–2019 | `COROLLA_EXHAUST_VVT_OCV_CONTROL_DUTY` |
| Motor regenerative break torque | 22 | DID `1069` | `7D2`→`7DA` | kilowatts | 2023–2021 | `COROLLA_MOTOR_REGENERATIVE_BREAK` |
| Motor regenerative break torque, requested | 22 | DID `1069` | `7D2`→`7DA` | kilowatts | 2023–2021 | `COROLLA_MOTOR_REGENERATIVE` |
| Rear motor regenerative break torque | 22 | DID `106A` | `7D2`→`7DA` | kilowatts | all | `COROLLA_REAR_MOTOR_REGENERATIVE` |
| Rear motor regenerative break torque, requested | 22 | DID `106A` | `7D2`→`7DA` | kilowatts | all | `COROLLA_REAR_MOTOR` |
| Air conditioning power consumption | 22 | DID `106E` | `747`→`74F` | kilowatts | 2023–2021 | `COROLLA_AC_POWER_CONS_747` |
| Air conditioning power consumption | 22 | DID `106E` | `7D2`→`7DA` | kilowatts | 2023–2021 | `COROLLA_AC_POWER_CONS` |
| Intake VVT target angle B1 | 22 | DID `106F` | `700`→`708` | degrees | 2027–2019 | `COROLLA_INTAKE_VVT_TARGET_ANGLE_B1` |
| Exhaust VVT target angle B1 | 22 | DID `1071` | `700`→`708` | degrees | 2027–2019 | `COROLLA_EXHAUST_VVT_TARGET_ANGLE_B1` |
| Engine oil pressure | 22 | DID `1074` | `700`→`708` | kilopascal | 2027–2019 | `COROLLA_EOP_2` |
| Idle spark advance control, cylinder 1 | 22 | DID `1078` | `700`→`708` | degrees | 2027–2019 | `COROLLA_IDLE_SAC_CYL_1` |
| Idle spark advance control, cylinder 2 | 22 | DID `1078` | `700`→`708` | degrees | 2027–2019 | `COROLLA_IDLE_SAC_CYL_2` |
| Idle spark advance control, cylinder 3 | 22 | DID `1078` | `700`→`708` | degrees | 2027–2019 | `COROLLA_IDLE_SAC_CYL_3` |
| Idle spark advance control, cylinder 4 | 22 | DID `1078` | `700`→`708` | degrees | 2027–2019 | `COROLLA_IDLE_SAC_CYL_4` |
| Intake air temperature | 22 | DID `107B` | `700`→`708` | celsius | 2027–2019 | `COROLLA_EOT_700` |
| Rough idle, cylinder 1 | 22 | DID `1084` | `700`→`708` | degrees | 2027–2019 | `COROLLA_ROUGH_IDLE_CYL_1` |
| Rough idle, cylinder 2 | 22 | DID `1084` | `700`→`708` | degrees | 2027–2019 | `COROLLA_ROUGH_IDLE_CYL_2` |
| Rough idle, cylinder 3 | 22 | DID `1084` | `700`→`708` | degrees | 2027–2019 | `COROLLA_ROUGH_IDLE_CYL_3` |
| Rough idle, cylinder 4 | 22 | DID `1084` | `700`→`708` | degrees | 2027–2019 | `COROLLA_ROUGH_IDLE_CYL_4` |
| Intake VVT change angle, bank 1 | 22 | DID `1087` | `700`→`708` | degrees | 2027–2019 | `COROLLA_INTAKE_VVT_CHANGE_ANGLE_BANK_1` |
| Exhaust VVT change angle, bank 1 | 22 | DID `1088` | `700`→`708` | degrees | 2027–2019 | `COROLLA_EXHAUST_VVT_ANGLE_B1` |
| Exhaust VVT hold learn value, bank 1 | 22 | DID `1089` | `700`→`708` | percent | 2027–2019 | `COROLLA_EXHAUST_VVT_HOLD_LEARN_B1` |
| Variable valve timing duty ratio, bank 1 | 22 | DID `108A` | `700`→`708` | percent | 2027–2019 | `COROLLA_VVT_IE_DUTY_RATIO_BANK_1` |
| Intake VVT most over-retarded learn value, bank 1 | 22 | DID `108D` | `700`→`708` | degrees | 2027–2019 | `COROLLA_INTAKE_VVT_OVER_RET_LEARN_B1` |
| Exhaust VVT timing most over-advanced learn value, bank 1 | 22 | DID `108F` | `700`→`708` | degrees | 2027–2019 | `COROLLA_EXHAUST_VVT_OVER_ADV_LEARN_B1` |
| Fuel filter temperature | 22 | DID `109A` | `700`→`708` | celsius | all | `COROLLA_FFT` |
| Motor RPM | 22 | DID `10A1` | `7D2`→`7DA` | rpm | 2025–2021 | `COROLLA_RPM` |
| Motor torque | 22 | DID `10A1` | `7D2`→`7DA` | newtonMeters | 2025–2021 | `COROLLA_TQ` |
| A/F ratio learn value high, bank 1 | 22 | DID `10A2` | `700`→`708` | percent | 2027–2019 | `COROLLA_AF_LEARN_HIGH_PORT_B1` |
| A/F ratio learn value idle, bank 1 | 22 | DID `10A2` | `700`→`708` | percent | 2027–2019 | `COROLLA_AF_LEARN_IDLE_PORT_B1` |
| A/F ratio learn value low, bank 1 | 22 | DID `10A2` | `700`→`708` | percent | 2027–2019 | `COROLLA_AF_LEARN_LOW_PORT_B1` |
| A/F ratio learn value mid.1, bank 1 | 22 | DID `10A2` | `700`→`708` | percent | 2027–2019 | `COROLLA_AF_LEARN_MID1_PORT_B1` |
| A/F ratio learn value mid.2, bank 1 | 22 | DID `10A2` | `700`→`708` | percent | 2027–2019 | `COROLLA_AF_LEARN_MID2_PORT_B1` |
| Rear motor speed | 22 | DID `10A2` | `7D2`→`7DA` | rpm | all | `COROLLA_RM_TQ_REQ` |
| Rear motor torque | 22 | DID `10A2` | `7D2`→`7DA` | newtonMeters | all | `COROLLA_RM_TQ` |
| Generator inverter temperature | 22 | DID `10A4` | `7D2`→`7DA` | celsius | 2023–2021 | `COROLLA_GEN_INVERTER_T` |
| Maximum motor inverter temperature | 22 | DID `10A5` | `7D2`→`7DA` | celsius | 2023–2021 | `COROLLA_MAX_MOTOR_INVERTER_T` |
| Misfire count, all cylinders | 22 | DID `10A5` | `700`→`708` | scalar | 2027–2019 | `COROLLA_MISFIRE_CNT` |
| Motor inverter temperature | 22 | DID `10A5` | `7D2`→`7DA` | celsius | 2023–2021 | `COROLLA_MOTOR_INVERTER_T` |
| Motor inverter temperature after ignition on | 22 | DID `10A5` | `7D2`→`7DA` | celsius | 2023–2021 | `COROLLA_MOTOR_INVERTER_T_ON` |
| Motor inverter, maximum temperature | 22 | DID `10A6` | `7D2`→`7DA` | celsius | all | `COROLLA_M_INVRT_MAX_T` |
| Rear motor inverter, coolant temperature | 22 | DID `10A6` | `7D2`→`7DA` | celsius | all | `COROLLA_RM_INVRT_COOL_T` |
| Misfire count, cylinder 1 | 22 | DID `10A7` | `700`→`708` | scalar | 2027–2019 | `COROLLA_MISFIRE_CYL1` |
| Misfire count, cylinder 2 | 22 | DID `10A7` | `700`→`708` | scalar | 2027–2019 | `COROLLA_MISFIRE_CYL2` |
| Misfire count, cylinder 3 | 22 | DID `10A7` | `700`→`708` | scalar | 2027–2019 | `COROLLA_MISFIRE_CYL3` |
| Misfire count, cylinder 4 | 22 | DID `10A7` | `700`→`708` | scalar | 2027–2019 | `COROLLA_MISFIRE_CYL4` |
| Generator inverter temperature | 22 | DID `10A8` | `7D2`→`7DA` | celsius | all | `COROLLA_GEN_INVERTER_T_7D2` |
| Generator inverter temperature after ignition on | 22 | DID `10A8` | `7D2`→`7DA` | celsius | all | `COROLLA_GEN_INVERTER_T_AFTER_ON` |
| Maximum generator inverter temperature | 22 | DID `10A8` | `7D2`→`7DA` | celsius | all | `COROLLA_MAX_GEN_INVERTER_T` |
| Misfire RPM | 22 | DID `10AA` | `700`→`708` | rpm | 2027–2019 | `COROLLA_MISFIRE_RPM` |
| Misfire load | 22 | DID `10AA` | `700`→`708` | percent | 2027–2019 | `COROLLA_MISFIRE_LOAD` |
| Misfire margin | 22 | DID `10AA` | `700`→`708` | rpm | 2027–2019 | `COROLLA_MISFIRE_MARGIN` |
| Inverter coolant temperature | 22 | DID `10B2` | `7D2`→`7DA` | celsius | 2025–2021 | `COROLLA_INVRT_COOLANT_T` |
| PM accumulation ratio - bank 1 | 22 | DID `1105` | `700`→`708` | percent | all | `COROLLA_PM_ACCUMULATION_RAT_1` |
| Inverter water pump duty | 22 | DID `1112` | `7D2`→`7DA` | percent | all | `COROLLA_INVERTER_WATER_PMP` |
| Injection feedback value 1 | 22 | DID `112B` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_1` |
| Injection feedback value 2 | 22 | DID `112B` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_2` |
| Injection feedback value 3 | 22 | DID `112B` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_3` |
| Injection feedback value 4 | 22 | DID `112B` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_4` |
| Injection volume - target | 22 | DID `112C` | `700`→`708` | unknown | all | `COROLLA_INJ_VOLUME_TGT` |
| Injection volume total | 22 | DID `112F` | `700`→`708` | unknown | all | `COROLLA_INJ_VOLUME_TOT` |
| Cylinder 1 injection volume | 22 | DID `1131` | `700`→`708` | unknown | all | `COROLLA_CYL_1_INJ_VOLUME` |
| Cylinder 2 injection volume | 22 | DID `1131` | `700`→`708` | unknown | all | `COROLLA_CYL_2_INJ_VOLUME` |
| Cylinder 3 injection volume | 22 | DID `1131` | `700`→`708` | unknown | all | `COROLLA_CYL_3_INJ_VOLUME` |
| Cylinder 4 injection volume | 22 | DID `1131` | `700`→`708` | unknown | all | `COROLLA_CYL_4_INJ_VOLUME` |
| Injection volume 1 | 22 | DID `118B` | `700`→`708` | unknown | all | `COROLLA_INJ_VOLUME_1` |
| Injection volume 2 | 22 | DID `118B` | `700`→`708` | unknown | all | `COROLLA_INJ_VOLUME_2` |
| Injection volume 3 | 22 | DID `118B` | `700`→`708` | unknown | all | `COROLLA_INJ_VOLUME_3` |
| Injection volume 5 | 22 | DID `118B` | `700`→`708` | unknown | all | `COROLLA_INJ_VOLUME_5` |
| Injection volume 6 | 22 | DID `118B` | `700`→`708` | unknown | all | `COROLLA_INJ_VOLUME_6` |
| Intercooler coolant temperature | 22 | DID `119C` | `700`→`708` | celsius | all | `COROLLA_INTERCOOLER_ECT` |
| Injection feedback value 1 | 22 | DID `11B8` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_1_700` |
| Injection feedback value 2 | 22 | DID `11B8` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_2_700` |
| Injection feedback value 3 | 22 | DID `11B8` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_3_700` |
| Injection feedback value 4 | 22 | DID `11B8` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_4_700` |
| Injection feedback value 5 | 22 | DID `11B8` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_5` |
| Injection feedback value 6 | 22 | DID `11B8` | `700`→`708` | unknown | all | `COROLLA_INJ_FEEDBACK_6` |
| Integrated engine run time | 22 | DID `15E8` | `700`→`708` | hours | 2023–2021 | `COROLLA_INTEGRATED_ENG_RUN` |
| Alternator output duty cycle | 22 | DID `15FA` | `700`→`708` | percent | 2027–2019 | `COROLLA_ALT_DUTY_CYCLE` |
| Lock up state | 22 | DID `1620` | `701`→`709` | offon | 2023–2019 | `COROLLA_LOCK_UP_STATE` |
| Transmission fluid pan temperature | 22 | DID `1627` | `701`→`709` | fahrenheit | 2025–2019 | `COROLLA_TF1_PAN` |
| Transmission fluid temperature, after the torque converter | 22 | DID `1628` | `701`→`709` | fahrenheit | all | `COROLLA_TF2_CONV` |
| Automatic transmission fluid thermal degradation estimate | 22 | DID `162B` | `701`→`709` | scalar | 2023–2019 | `COROLLA_ATF_THERMAL_DEGRAD_EST` |
| Synchronize stroke sensor position | 22 | DID `1634` | `701`→`709` | millimeters | 2023–2019 | `COROLLA_SYNCHRONIZE_STROKE` |
| Transmission fluid temperature | 22 | DID `1638` | `700`→`708` | celsius | all | `COROLLA_ATF_TEMP` |
| Coolant temperature | 22 | DID `1F05` | `7D2`→`7DA` | celsius | 2025–2021 | `COROLLA_COOL_T` |
| Catalyst temperature bank 2 sensor 1 | 22 | DID `1F3D` | `700`→`708` | fahrenheit | all | `COROLLA_CAT_T_BANK_2_SENS_1` |
| Catalyst temperature bank 2 sensor 2 | 22 | DID `1F3F` | `700`→`708` | fahrenheit | all | `COROLLA_CAT_T_BANK_2_SENS_2` |
| Ambient temperature | 22 | DID `1F46` | `7D2`→`7DA` | celsius | 2025–2021 | `COROLLA_AAT_7D2` |
| Engine oil temperature, variation 2 | 22 | DID `1F5C` | `700`→`708` | celsius | 2027–2019 | `COROLLA_EOT_V2` |
| Intake air temperature, bank 1 sensor 1 | 22 | DID `1F77` | `700`→`708` | celsius | all | `COROLLA_IAT_B1S1` |
| Intake air temperature, bank 1 sensor 2 | 22 | DID `1F77` | `700`→`708` | celsius | all | `COROLLA_IAT_B1S2` |
| Intercooler water pump | 22 | DID `2820` | `700`→`708` | percent | all | `COROLLA_INTERCOOLER_WATER` |
| Electric water pump | 22 | DID `2827` | `700`→`708` | rpm | 2027–2019 | `COROLLA_ELECTRIC_WATER_PUMP` |
| Electric thermostat duty ratio | 22 | DID `2829` | `700`→`708` | percent | 2023–2019 | `COROLLA_ELECTRIC_THERMOSTAT_DUTY_RATIO` |
| Coolant water route switching valve 1, closed? | 22 | DID `282C` | `700`→`708` | noyes | 2027–2019 | `COROLLA_COOLANT_VALVE_1_CLOSE` |
| Variable valve timing opening angle bank 1 | 22 | DID `2843` | `700`→`708` | percent | 2027–2019 | `COROLLA_VVT_IE_OPENING_ANGLE_BANK_1` |
| Coolant water route switching valve 2, closed? | 22 | DID `2847` | `700`→`708` | noyes | 2023–2019 | `COROLLA_COOLANT_VALVE_2_CLOSE` |
| Engine oil pressure control valve | 22 | DID `2848` | `700`→`708` | milliamps | 2027–2019 | `COROLLA_EOP_CONTROL_VALVE` |

### Battery (205)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Battery voltage | 21 | LocalId `01` | `7E0`→`7E8` | volts | ?–2008 | `COROLLA_BATTERY_VOLTAGE_7E0_V3` |
| Battery voltage | 21 | LocalId `01` | `7E0`→`7E8` | volts | 2018–2010 | `COROLLA_BATTERY_VOLTAGE_7E0_V2` |
| Battery voltage | 21 | LocalId `01` | `7E0`→`7E8` | volts | 2026–2020 | `COROLLA_BATTERY_VOLTAGE_7E0` |
| State of charge, all bat | 21 | LocalId `01` | `7E2`→`7EA` | percent | all | `COROLLA_ST_CHG_ALL_BAT` |
| Air fuel sensor voltage, bank 1 sensor 1 | 21 | LocalId `04` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_AFS_VOLTAGE_B1S1` |
| Battery voltage | 21 | LocalId `13` | `7C0`→`7C8` | volts | 2018–2008 | `COROLLA_BAT_V` |
| +BM voltage | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_BM_V` |
| Auxiliary battery temperature | 21 | LocalId `41` | `7E2`→`7EA` | scalar | 2023–2021 | `COROLLA_AUXILIARY_BAT_T` |
| Battery current | 21 | LocalId `42` | `7E0`→`7E8` | amps | 2026–2008 | `COROLLA_BAT_CURRENT` |
| Battery temperature | 21 | LocalId `42` | `7E0`→`7E8` | celsius | 2026–2008 | `COROLLA_BAT_T` |
| Regenerative operation | 21 | LocalId `48` | `7B0`→`7B8` | newtonMeters | 2023–2021 | `COROLLA_FR_REGEN_OPERATION` |
| Regenerative request | 21 | LocalId `48` | `7B0`→`7B8` | newtonMeters | 2023–2021 | `COROLLA_FR_REGEN_REQUEST` |
| Regen cooperation | 21 | LocalId `58` | `7B0`→`7B8` | offon | 2023–2021 | `COROLLA_REGEN_COOPERATION` |
| Input over-voltage to converter | 21 | LocalId `74` | `7E2`→`7EA` | offon | all | `COROLLA_OVERVOLTAGE_INPUT` |
| Input over-voltage to inverter | 21 | LocalId `74` | `7E2`→`7EA` | offon | all | `COROLLA_OVERVOLTAGE_INPUT_INVERTER` |
| Vh-voltage after boosting | 21 | LocalId `74` | `7E2`→`7EA` | volts | all | `COROLLA_VH_V_AFTER_BOOSTING_7E2` |
| Vl-voltage before boosting | 21 | LocalId `74` | `7E2`→`7EA` | volts | all | `COROLLA_VL_V_BEFORE_BOOSTING_7E2` |
| Auxiliary battery voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_AUXILIARY_BAT_V` |
| Battery block 1 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V01` |
| Battery block 10 voltage, raw count | 21 | LocalId `81` | `7E2`→`7EA` | scalar | all | `COROLLA_BAT_BLOCK_V_V10_RAW` |
| Battery block 11 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V11` |
| Battery block 12 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V12` |
| Battery block 13 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V13` |
| Battery block 14 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V14` |
| Battery block 16 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V16` |
| Battery block 17 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V17` |
| Battery block 2 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V02` |
| Battery block 3 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V03` |
| Battery block 4 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V04` |
| Battery block 5 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V05` |
| Battery block 6 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V06` |
| Battery block 7 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V07` |
| Battery block 8 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V08` |
| Battery block 9 voltage | 21 | LocalId `81` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_V_V09` |
| Output speed sensor voltage | 21 | LocalId `81` | `7E0`→`7E8` | volts | 2026–2010 | `COROLLA_NOUT_SENS_V` |
| Turbine speed sensor voltage | 21 | LocalId `81` | `7E0`→`7E8` | volts | 2026–2010 | `COROLLA_NT_SENS_V` |
| High voltage battery intake air temperature | 21 | LocalId `87` | `7E2`→`7EA` | celsius | all | `COROLLA_HVBAT_IAT` |
| Accumulated time of battery low | 21 | LocalId `92` | `7E2`→`7EA` | scalar | all | `COROLLA_ACCUMULATED_TIME_BAT` |
| Accumulated time of battery too high | 21 | LocalId `92` | `7E2`→`7EA` | scalar | all | `COROLLA_ACCUMULATED_TIME_BAT_TOO` |
| Battery block number with, maximum voltage | 21 | LocalId `92` | `7E2`→`7EA` | scalar | all | `COROLLA_BAT_BLOCK_NUMBER_MAX_V` |
| Battery block number with, minimum voltage | 21 | LocalId `92` | `7E2`→`7EA` | scalar | all | `COROLLA_BAT_BLOCK_NUMBER_MIN_V` |
| Battery block, maximum voltage | 21 | LocalId `92` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_MAX_V` |
| Battery block, minimum voltage | 21 | LocalId `92` | `7E2`→`7EA` | volts | all | `COROLLA_BAT_BLOCK_MIN_V` |
| Number of battery blocks | 21 | LocalId `92` | `7E2`→`7EA` | scalar | all | `COROLLA_NUM_BAT_BLOCKS` |
| Delta SOC | 21 | LocalId `98` | `7E2`→`7EA` | percent | all | `COROLLA_DELTA_SOC` |
| High voltage battery charge control, kw | 21 | LocalId `98` | `7E2`→`7EA` | scalar | all | `COROLLA_HVBAT_CHG_CTRL_KW` |
| High voltage battery discharge control, kw | 21 | LocalId `98` | `7E2`→`7EA` | scalar | all | `COROLLA_HVBAT_DCHG_CTRL_KW` |
| SOC at ignition on | 21 | LocalId `98` | `7E2`→`7EA` | percent | all | `COROLLA_SOC_AFTER_IG_ON` |
| SOC max | 21 | LocalId `98` | `7E2`→`7EA` | percent | all | `COROLLA_SOC_MAX` |
| SOC min | 21 | LocalId `98` | `7E2`→`7EA` | percent | all | `COROLLA_SOC_MIN` |
| Engine control module control mode, driving control mode=1,current sensor offset mode=2,external charge control mode=3,power supply end mode=4 | 21 | LocalId `9B` | `7E2`→`7EA` | scalar | all | `COROLLA_ENG_CTRL_MODULE_CTRL_1_2_3_4` |
| Charge contactor current | 21 | LocalId `A3` | `7B0`→`7B8` | milliamps | 2023–2021 | `COROLLA_SCC_SOLENOID_CURRENT` |
| Main connector solenoid current | 21 | LocalId `A3` | `7B0`→`7B8` | milliamps | 2023–2021 | `COROLLA_SMC_SOLENOID_CURRENT` |
| Main relay a, solenoid current | 21 | LocalId `A3` | `7B0`→`7B8` | milliamps | 2023–2021 | `COROLLA_SLA_SOLENOID_CURRENT` |
| Main relay r solenoid current | 21 | LocalId `A3` | `7B0`→`7B8` | milliamps | 2023–2021 | `COROLLA_SLR_SOLENOID_CURRENT` |
| Relay control solenoid current | 21 | LocalId `A3` | `7B0`→`7B8` | milliamps | 2023–2021 | `COROLLA_SRC_SOLENOID_CURRENT` |
| Service contactor solenoid current | 21 | LocalId `A3` | `7B0`→`7B8` | milliamps | 2023–2021 | `COROLLA_SSC_SOLENOID_CURRENT` |
| HV battery charge, hybrid control | 21 | LocalId `C3` | `7E2`→`7EA` | percent | all | `COROLLA_HV_SOC` |
| HV battery discharge power limit | 21 | LocalId `C3` | `7E2`→`7EA` | watts | all | `COROLLA_WOUT` |
| Power resource current | 21 | LocalId `C3` | `7E2`→`7EA` | amps | all | `COROLLA_IB` |
| Power resource voltage | 21 | LocalId `C3` | `7E2`→`7EA` | volts | all | `COROLLA_VB` |
| Boost converter carrier frequency | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_CONV_CARRIER` |
| Boost converter gate | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_CONV_GATE` |
| Boost converter input voltage | 21 | LocalId `C4` | `7E2`→`7EA` | volts | all | `COROLLA_VL` |
| Boost converter output voltage | 21 | LocalId `C4` | `7E2`→`7EA` | volts | all | `COROLLA_VH` |
| Boost converter pressure ratio | 21 | LocalId `C4` | `7E2`→`7EA` | percent | all | `COROLLA_BOOST_RATIO` |
| Boost converter temperature | 21 | LocalId `C4` | `7E2`→`7EA` | celsius | all | `COROLLA_CONV_T` |
| Main battery charging requested | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_CHARGE_REQ` |
| Short circuit wave highest value | 21 | LocalId `C4` | `7E2`→`7EA` | volts | all | `COROLLA_SHORT_WAVE_V` |
| System main relay 1 | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_SMR1` |
| System main relay 2 | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_SMR2` |
| System main relay 3 | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_SMR3` |
| Battery block 1 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V01` |
| Battery block 10 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V10` |
| Battery block 11 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V11` |
| Battery block 12 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V12` |
| Battery block 13 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V13` |
| Battery block 14 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V14` |
| Battery block 15 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V15` |
| Battery block 2 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V02` |
| Battery block 3 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V03` |
| Battery block 4 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V04` |
| Battery block 5 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V05` |
| Battery block 6 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V06` |
| Battery block 7 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V07` |
| Battery block 8 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V08` |
| Battery block 9 voltage | 21 | LocalId `CE` | `7E2`→`7EA` | volts | all | `COROLLA_BATTERY_BLOCK_VOL_V09` |
| HV battery block 1 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_1_V` |
| HV battery block 10 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_10_V` |
| HV battery block 11 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_11_V` |
| HV battery block 12 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_12_V` |
| HV battery block 13 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_13_V` |
| HV battery block 14 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_14_V` |
| HV battery block 2 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_2_V` |
| HV battery block 3 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_3_V` |
| HV battery block 4 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_4_V` |
| HV battery block 5 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_5_V` |
| HV battery block 6 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_6_V` |
| HV battery block 7 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_7_V` |
| HV battery block 8 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_8_V` |
| HV battery block 9 voltage | 21 | LocalId `CE` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_9_V` |
| HV battery charge | 21 | LocalId `CE` | `7E3`→`7EB` | percent | all | `COROLLA_HVBAT_SOC` |
| HV battery current | 21 | LocalId `CE` | `7E3`→`7EB` | amps | all | `COROLLA_HVBAT_I` |
| Auxiliary battery voltage | 21 | LocalId `CF` | `7E3`→`7EB` | volts | all | `COROLLA_AUX_V` |
| HV battery charge power limit | 21 | LocalId `CF` | `7E3`→`7EB` | kilowatts | all | `COROLLA_HVBAT_CHG_LIM` |
| HV battery charge spread | 21 | LocalId `CF` | `7E3`→`7EB` | percent | all | `COROLLA_HVBAT_DELTA_SOC` |
| HV battery discharge power limit | 21 | LocalId `CF` | `7E3`→`7EB` | kilowatts | all | `COROLLA_HVBAT_DISCHG_LIM` |
| HV battery fan motor voltage | 21 | LocalId `CF` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_FAN_V` |
| HV battery fan speed | 21 | LocalId `CF` | `7E3`→`7EB` | scalar | all | `COROLLA_HVBAT_FAN` |
| HV battery intake air temperature | 21 | LocalId `CF` | `7E3`→`7EB` | celsius | all | `COROLLA_HVBAT_INTAKE_T` |
| HV battery temperature 1 | 21 | LocalId `CF` | `7E3`→`7EB` | celsius | all | `COROLLA_HVBAT_T_1` |
| HV battery temperature 2 | 21 | LocalId `CF` | `7E3`→`7EB` | celsius | all | `COROLLA_HVBAT_T_2` |
| HV battery temperature 3 | 21 | LocalId `CF` | `7E3`→`7EB` | celsius | all | `COROLLA_HVBAT_T_3` |
| HV battery DC inhibit time | 21 | LocalId `D0` | `7E3`→`7EB` | seconds | all | `COROLLA_HVBAT_DC_INHIBIT_TIME` |
| HV battery block 1 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_1_R` |
| HV battery block 10 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_10_R` |
| HV battery block 11 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_11_R` |
| HV battery block 12 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_12_R` |
| HV battery block 13 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_13_R` |
| HV battery block 14 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_14_R` |
| HV battery block 2 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_2_R` |
| HV battery block 3 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_3_R` |
| HV battery block 4 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_4_R` |
| HV battery block 5 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_5_R` |
| HV battery block 6 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_6_R` |
| HV battery block 7 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_7_R` |
| HV battery block 8 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_8_R` |
| HV battery block 9 internal resistance | 21 | LocalId `D0` | `7E3`→`7EB` | milliohms | all | `COROLLA_HVBAT_BLOCK_9_R` |
| HV battery block count | 21 | LocalId `D0` | `7E3`→`7EB` | scalar | all | `COROLLA_HVBAT_BLOCKS` |
| HV battery block voltage, highest | 21 | LocalId `D0` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_V_MAX` |
| HV battery block voltage, lowest | 21 | LocalId `D0` | `7E3`→`7EB` | volts | all | `COROLLA_HVBAT_BLOCK_V_MIN` |
| HV battery block with the highest voltage | 21 | LocalId `D0` | `7E3`→`7EB` | scalar | all | `COROLLA_HVBAT_BLOCK_V_MAX_NO` |
| HV battery block with the lowest voltage | 21 | LocalId `D0` | `7E3`→`7EB` | scalar | all | `COROLLA_HVBAT_BLOCK_V_MIN_NO` |
| HV battery high charge time | 21 | LocalId `D0` | `7E3`→`7EB` | seconds | all | `COROLLA_HVBAT_HIGH_TIME` |
| HV battery hot temperature time | 21 | LocalId `D0` | `7E3`→`7EB` | seconds | all | `COROLLA_HVBAT_HOT_TIME` |
| HV battery low charge time | 21 | LocalId `D0` | `7E3`→`7EB` | seconds | all | `COROLLA_HVBAT_LOW_TIME` |
| Aux battery voltage | 22 | DID `1002` | `7D2`→`7DA` | volts | 2023–2021 | `COROLLA_AUX_BAT_V` |
| Battery voltage | 22 | DID `1002` | `700`→`708` | volts | 2027–2019 | `COROLLA_12V_V` |
| Distance since last battery cable disconnection | 22 | DID `106C` | `700`→`708` | kilometers | 2027–2019 | `COROLLA_DIST_SINCE_BAT_DISC` |
| HV battery charge, maximum | 22 | DID `106C` | `7D2`→`7DA` | percent | 2025–2021 | `COROLLA_HVBAT_SOC_MAX` |
| HV battery charge, minimum | 22 | DID `106C` | `7D2`→`7DA` | percent | 2025–2021 | `COROLLA_HVBAT_SOC_MIN` |
| 12V battery voltage before system main relay | 22 | DID `107E` | `7D2`→`7DA` | volts | all | `COROLLA_12V_BAT_V_BEFORE_SMR` |
| Vh-voltage after boosting | 22 | DID `10B0` | `7D2`→`7DA` | volts | 2023–2021 | `COROLLA_VH_V_AFTER_BOOSTING` |
| Vl-voltage before boosting | 22 | DID `10B0` | `7D2`→`7DA` | volts | 2023–2021 | `COROLLA_VL_V_BEFORE_BOOSTING` |
| DC-DC converter low side voltage | 22 | DID `111D` | `7D2`→`7DA` | volts | all | `COROLLA_DC_DC_CONV_LOW_SIDE_V` |
| DC-DC converter high side voltage | 22 | DID `111E` | `7D2`→`7DA` | volts | all | `COROLLA_DC_DC_CONV_HIGH_SIDE_V` |
| DC-DC converter, target voltage before charging | 22 | DID `111F` | `7D2`→`7DA` | volts | all | `COROLLA_DC_DC_CONV_TGT_V` |
| 2nd turbocharger outlet pressure | 22 | DID `11AF` | `700`→`708` | kilopascal | all | `COROLLA_2ND_TRUBOCHARGER_OUTLET_P` |
| 1st turbocharger outlet pressure, control valve | 22 | DID `11CD` | `700`→`708` | kilopascal | all | `COROLLA_1ST_TRUBOCHARGER_P` |
| 2nd turbocharger outlet pressure, control valve | 22 | DID `11CD` | `700`→`708` | kilopascal | all | `COROLLA_2ND_TRUBOCHARGER_P` |
| Battery status of full charge | 22 | DID `15E5` | `700`→`708` | ampereHours | 2023–2021 | `COROLLA_BAT_STAT_FULL_CHG` |
| Dark current of battery | 22 | DID `15E7` | `700`→`708` | milliamps | 2023–2021 | `COROLLA_DARK_CURRENT_BAT` |
| Aux. battery capacity after IG OFF | 22 | DID `15E8` | `700`→`708` | ampereHours | 2023–2021 | `COROLLA_AUX_BAT_CAP_AFTER_IG_OFF` |
| Aux. battery capacity after IG ON | 22 | DID `15E8` | `700`→`708` | ampereHours | 2023–2021 | `COROLLA_AUX_BAT_CAP_AFTER_IG_ON` |
| Charging integrated current of aux. battery | 22 | DID `15E8` | `700`→`708` | ampereHours | 2023–2021 | `COROLLA_CHG_INTEGRATED` |
| Discharging integrated current of aux. battery | 22 | DID `15E8` | `700`→`708` | ampereHours | 2023–2021 | `COROLLA_DISCHARGING` |
| 12V battery voltage | 22 | DID `15EE` | `7D2`→`7DA` | volts | 2025–2021 | `COROLLA_12V_V_7D2` |
| Voltage of battery sensor | 22 | DID `15EE` | `700`→`708` | volts | 2023–2021 | `COROLLA_V_BATSENS` |
| Sleep time of battery sensor | 22 | DID `15F0` | `700`→`708` | hours | 2023–2021 | `COROLLA_SLEEP_TIME_BATSENS` |
| Initial engine battery voltage lower limit | 22 | DID `15F6` | `700`→`708` | volts | all | `COROLLA_INITIAL_ENG_BAT_V_LO` |
| 12V battery current | 22 | DID `15F7` | `7D2`→`7DA` | amps | 2025–2021 | `COROLLA_12V_C` |
| Battery current | 22 | DID `15F7` | `700`→`708` | amps | 2023–2021 | `COROLLA_BAT_CURRENT_700` |
| 12V battery temperature | 22 | DID `15F8` | `7D2`→`7DA` | celsius | 2025–2021 | `COROLLA_12V_T` |
| Battery temperature | 22 | DID `15F8` | `700`→`708` | celsius | 2023–2021 | `COROLLA_BAT_T_700` |
| HV battery charge voltage | 22 | DID `1609` | `7D2`→`7DA` | volts | all | `COROLLA_HVBAT_CHRG_V` |
| HV battery charge, displayed | 22 | DID `1739` | `745`→`74D` | percent | all | `COROLLA_HVBAT_SOC_DISPLAY` |
| Auxiliary battery current | 22 | DID `1802` | `7D2`→`7DA` | amps | 2023–2021 | `COROLLA_AUXILIARY_BAT` |
| Hybrid battery 1 fan | 22 | DID `1802` | `747`→`74F` | percent | 2023–2021 | `COROLLA_HYBRID_BAT_1_FAN_747` |
| Hybrid battery 1 fan | 22 | DID `1802` | `7D2`→`7DA` | percent | 2023–2021 | `COROLLA_HYBRID_BAT_1_FAN` |
| Hybrid battery intake air temperature 1 | 22 | DID `180B` | `747`→`74F` | fahrenheit | 2023–2021 | `COROLLA_HYBRID_BAT_IAT_1` |
| Hybrid battery intake air temperature 2 | 22 | DID `180B` | `747`→`74F` | fahrenheit | 2023–2021 | `COROLLA_HYBRID_BAT_IAT_2` |
| Battery temperature 01 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_01` |
| Battery temperature 02 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_02` |
| Battery temperature 03 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_03` |
| Battery temperature 04 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_04` |
| Battery temperature 05 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_05` |
| Battery temperature 06 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_06` |
| Battery temperature 07 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_07` |
| Battery temperature 08 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_08` |
| Battery temperature 09 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_09` |
| Battery temperature 10 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_10` |
| Battery temperature 11 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_11` |
| Battery temperature 12 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_12` |
| Battery temperature 13 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_13` |
| Battery temperature 14 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_14` |
| Battery temperature 15 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_15` |
| Battery temperature 16 | 22 | DID `1814` | `747`→`74F` | celsius | 2023–2021 | `COROLLA_BAT_T_16` |
| Hybrid battery temperature 1 | 22 | DID `1814` | `7D2`→`7DA` | fahrenheit | 2023–2021 | `COROLLA_HYBRID_BAT_T_1` |
| Hybrid battery temperature 2 | 22 | DID `1814` | `7D2`→`7DA` | fahrenheit | 2023–2021 | `COROLLA_HYBRID_BAT_T_2` |
| Hybrid battery temperature 3 | 22 | DID `1814` | `7D2`→`7DA` | fahrenheit | 2023–2021 | `COROLLA_HYBRID_BAT_T_3` |
| Hybrid battery block 1 average voltage | 22 | DID `1819` | `747`→`74F` | fahrenheit | all | `COROLLA_HYBRID_BAT_BLOCK_1_V` |
| Hybrid battery block 2 average voltage | 22 | DID `1819` | `747`→`74F` | fahrenheit | all | `COROLLA_HYBRID_BAT_BLOCK_2_V` |
| Hybrid battery block 3 average voltage | 22 | DID `1819` | `747`→`74F` | fahrenheit | all | `COROLLA_HYBRID_BAT_BLOCK_3_V` |
| Hybrid battery block 4 average voltage | 22 | DID `1819` | `747`→`74F` | fahrenheit | all | `COROLLA_HYBRID_BAT_BLOCK_4_V` |
| Hybrid battery block 5 average voltage | 22 | DID `1819` | `747`→`74F` | fahrenheit | all | `COROLLA_HYBRID_BAT_BLOCK_5_V` |
| Battery heater temperature | 22 | DID `1824` | `747`→`74F` | celsius | all | `COROLLA_BAT_HEATER_T` |
| Hybrid battery heater temperature 2 | 22 | DID `1825` | `747`→`74F` | fahrenheit | all | `COROLLA_HYBRID_BAT_HEATER_T_2` |
| HV battery maximum temperature | 22 | DID `1829` | `7D2`→`7DA` | celsius | all | `COROLLA_HVBAT_MAX_T` |
| HV battery minimum temperature | 22 | DID `182A` | `7D2`→`7DA` | celsius | all | `COROLLA_HVBAT_MIN_T` |
| 12V battery voltage smoothed | 22 | DID `1F42` | `7D2`→`7DA` | volts | 2023–2021 | `COROLLA_12V_BAT_V_SMOOTHED` |
| State of charge | 22 | DID `1F5B` | `7D2`→`7DA` | percent | 2025–2021 | `COROLLA_SOC` |
| HV battery current | 22 | DID `1F9A` | `7D2`→`7DA` | amps | 2025–2021 | `COROLLA_HVBAT_C` |
| HV battery voltage | 22 | DID `1F9A` | `7D2`→`7DA` | volts | 2025–2021 | `COROLLA_HVBAT_V` |
| Hybrid battery current | 22 | DID `1F9A` | `747`→`74F` | amps | 2023–2021 | `COROLLA_HYBRID_BAT_CURRENT` |
| Battery temperature | 22 | DID `1FF8` | `700`→`708` | fahrenheit | all | `COROLLA_BAT_T_700_2` |

### Battery.Cells (96)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| HV battery cell #01 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C01_V` |
| HV battery cell #02 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C02_V` |
| HV battery cell #03 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C03_V` |
| HV battery cell #04 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C04_V` |
| HV battery cell #05 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C05_V` |
| HV battery cell #06 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C06_V` |
| HV battery cell #07 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C07_V` |
| HV battery cell #08 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C08_V` |
| HV battery cell #09 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C09_V` |
| HV battery cell #10 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C10_V` |
| HV battery cell #11 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C11_V` |
| HV battery cell #12 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C12_V` |
| HV battery cell #13 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C13_V` |
| HV battery cell #14 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C14_V` |
| HV battery cell #15 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C15_V` |
| HV battery cell #16 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C16_V` |
| HV battery cell #17 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C17_V` |
| HV battery cell #18 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C18_V` |
| HV battery cell #19 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C19_V` |
| HV battery cell #20 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C20_V` |
| HV battery cell #21 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C21_V` |
| HV battery cell #22 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C22_V` |
| HV battery cell #23 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C23_V` |
| HV battery cell #24 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C24_V` |
| HV battery cell #25 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C25_V` |
| HV battery cell #26 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C26_V` |
| HV battery cell #27 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C27_V` |
| HV battery cell #28 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C28_V` |
| HV battery cell #29 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C29_V` |
| HV battery cell #30 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C30_V` |
| HV battery cell #31 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C31_V` |
| HV battery cell #32 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C32_V` |
| HV battery cell #33 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C33_V` |
| HV battery cell #34 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C34_V` |
| HV battery cell #35 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C35_V` |
| HV battery cell #36 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C36_V` |
| HV battery cell #37 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C37_V` |
| HV battery cell #38 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C38_V` |
| HV battery cell #39 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C39_V` |
| HV battery cell #40 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C40_V` |
| HV battery cell #41 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C41_V` |
| HV battery cell #42 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C42_V` |
| HV battery cell #43 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C43_V` |
| HV battery cell #44 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C44_V` |
| HV battery cell #45 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C45_V` |
| HV battery cell #46 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C46_V` |
| HV battery cell #47 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C47_V` |
| HV battery cell #48 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C48_V` |
| HV battery cell #49 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C49_V` |
| HV battery cell #50 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C50_V` |
| HV battery cell #51 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C51_V` |
| HV battery cell #52 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C52_V` |
| HV battery cell #53 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C53_V` |
| HV battery cell #54 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C54_V` |
| HV battery cell #55 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C55_V` |
| HV battery cell #56 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C56_V` |
| HV battery cell #57 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C57_V` |
| HV battery cell #58 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C58_V` |
| HV battery cell #59 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C59_V` |
| HV battery cell #60 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C60_V` |
| HV battery cell #61 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C61_V` |
| HV battery cell #62 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C62_V` |
| HV battery cell #63 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C63_V` |
| HV battery cell #64 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C64_V` |
| HV battery cell #65 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C65_V` |
| HV battery cell #66 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C66_V` |
| HV battery cell #67 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C67_V` |
| HV battery cell #68 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C68_V` |
| HV battery cell #69 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C69_V` |
| HV battery cell #70 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C70_V` |
| HV battery cell #71 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C71_V` |
| HV battery cell #72 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C72_V` |
| HV battery cell #73 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C73_V` |
| HV battery cell #74 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C74_V` |
| HV battery cell #75 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C75_V` |
| HV battery cell #76 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C76_V` |
| HV battery cell #77 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C77_V` |
| HV battery cell #78 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C78_V` |
| HV battery cell #79 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C79_V` |
| HV battery cell #80 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C80_V` |
| HV battery cell #81 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C81_V` |
| HV battery cell #82 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C82_V` |
| HV battery cell #83 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C83_V` |
| HV battery cell #84 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C84_V` |
| HV battery cell #85 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C85_V` |
| HV battery cell #86 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C86_V` |
| HV battery cell #87 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C87_V` |
| HV battery cell #88 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C88_V` |
| HV battery cell #89 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C89_V` |
| HV battery cell #90 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C90_V` |
| HV battery cell #91 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C91_V` |
| HV battery cell #92 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C92_V` |
| HV battery cell #93 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C93_V` |
| HV battery cell #94 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C94_V` |
| HV battery cell #95 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C95_V` |
| HV battery cell #96 voltage | 22 | DID `182E` | `747`→`74F` | volts | 2025–2023 | `COROLLA_HVBAT_C96_V` |

### Transmission (52)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Torque converter and TE1 on | 21 | LocalId `39` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_TQ_CONV_TE1_ON` |
| Shift sensor main | 21 | LocalId `41` | `7E2`→`7EA` | volts | 2023–2021 | `COROLLA_SHIFT_SENS_MAIN` |
| Shift sensor select main | 21 | LocalId `41` | `7E2`→`7EA` | volts | 2023–2021 | `COROLLA_SHIFT_SENS_SELECT` |
| Shift sensor select sub | 21 | LocalId `41` | `7E2`→`7EA` | volts | 2023–2021 | `COROLLA_SHIFT_SENS_SELECT_SUB` |
| Shift sensor sub | 21 | LocalId `41` | `7E2`→`7EA` | volts | 2023–2021 | `COROLLA_SHIFT_SENS_SUB` |
| Boost converter temperature at ignition on | 21 | LocalId `74` | `7E2`→`7EA` | celsius | all | `COROLLA_BOOST_CONV_T_AFTER_ON` |
| Boost converter temperature max | 21 | LocalId `74` | `7E2`→`7EA` | celsius | all | `COROLLA_BOOST_CONV_T_MAX` |
| Boost converter temperature, lower | 21 | LocalId `74` | `7E2`→`7EA` | celsius | all | `COROLLA_BOOST_CONV_T_LO` |
| Boost converter temperature, upper | 21 | LocalId `74` | `7E2`→`7EA` | celsius | all | `COROLLA_BOOST_CONV_T_HI` |
| Converter gate status | 21 | LocalId `74` | `7E2`→`7EA` | offon | all | `COROLLA_CONV_GATE_STAT` |
| Prohibit DC/DC converter signal | 21 | LocalId `75` | `7E2`→`7EA` | offon | all | `COROLLA_PROHIBIT_DC_DC_CONV` |
| Converter fail | 21 | LocalId `79` | `7E2`→`7EA` | offon | all | `COROLLA_CONV_FAIL` |
| Converter shutdown | 21 | LocalId `79` | `7E2`→`7EA` | offon | all | `COROLLA_CONV_SHUTDOWN` |
| Converter carrier frequency, 9.55khz=0,9.13khz=1,8.71khz=2,8.29khz=3,7.87khz=4,7.45khz=5,4.8khz=6 | 21 | LocalId `7D` | `7E2`→`7EA` | scalar | all | `COROLLA_CONV_CARRIER_9_0_9_1_8_2_8_3_7_4_7_5_4_6` |
| Transmission fluid temperature, variant 10 | 21 | LocalId `82` | `7E1`→`7E9` | celsius | all | `COROLLA_ATF_T_V_10_7E1` |
| Transmission fluid temperature, variant 11 | 21 | LocalId `82` | `7E1`→`7E9` | celsius | all | `COROLLA_ATF_T_V_11` |
| Transmission temperature, pan | 21 | LocalId `82` | `7E0`→`7E8` | celsius | 2026–2010 | `COROLLA_ATF_PAN_T` |
| Transmission temperature, torque converter | 21 | LocalId `82` | `7E0`→`7E8` | celsius | 2026–2010 | `COROLLA_ATF_TQC_T` |
| Transmission oil pressure calibration, complete | 21 | LocalId `83` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_TRANS_OIL_PRESS` |
| Gear | 21 | LocalId `85` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_GEAR` |
| Gear lock-up | 21 | LocalId `85` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_GEAR_LOCKUP` |
| Shift position sensor voltage | 21 | LocalId `C3` | `7E2`→`7EA` | volts | all | `COROLLA_SHIFT_POS_V` |
| Shift select sensor main voltage | 21 | LocalId `C3` | `7E2`→`7EA` | volts | all | `COROLLA_SELECT_MAIN_V` |
| Shift select sensor sub voltage | 21 | LocalId `C3` | `7E2`→`7EA` | volts | all | `COROLLA_SELECT_SUB_V` |
| Shift sensor main voltage | 21 | LocalId `C3` | `7E2`→`7EA` | volts | all | `COROLLA_SHIFT_MAIN_V` |
| Shift sensor sub voltage | 21 | LocalId `C3` | `7E2`→`7EA` | volts | all | `COROLLA_SHIFT_SUB_V` |
| Shift in drive | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_SHIFT_D` |
| Transmission fluid temperature, variant 12 | 21 | LocalId `D9` | `7E1`→`7E9` | celsius | all | `COROLLA_ATF_T_V_12` |
| Transmission fluid temperature, variant 14 | 21 | LocalId `D9` | `7E0`→`7E8` | celsius | 2010–2008 | `COROLLA_ATF_T_V_14` |
| Transmission fluid temperature, variant 14 | 21 | LocalId `D9` | `7E1`→`7E9` | celsius | all | `COROLLA_ATF_T_V_14_7E1` |
| Transmission fluid temperature, variant 21 | 21 | LocalId `D9` | `7E0`→`7E8` | celsius | 2010–2008 | `COROLLA_ATF_T_V_21` |
| Transmission fluid temperature, variant 21 | 21 | LocalId `D9` | `7E1`→`7E9` | celsius | all | `COROLLA_ATF_T_V_21_7E1` |
| Transmission fluid temperature, variant 5 | 21 | LocalId `D9` | `7E0`→`7E8` | celsius | 2010–2008 | `COROLLA_ATF_T_V_5` |
| Transmission fluid temperature, variant 8 | 21 | LocalId `D9` | `7E0`→`7E8` | celsius | 2010–2008 | `COROLLA_ATF_T_V_8` |
| Transmission fluid temperature, variant 9 | 21 | LocalId `D9` | `7E1`→`7E9` | celsius | all | `COROLLA_ATF_T_V_9` |
| Current gear | 21 | LocalId `DA` | `7E0`→`7E8` | scalar | 2010–2008 | `COROLLA_GEAR_V3` |
| Front axle coupling clutch current | 22 | DID `100E` | `7B1`→`7B9` | amps | all | `COROLLA_FRONT_AXLE_COUPLING` |
| Left coupling clutch current | 22 | DID `100E` | `7B1`→`7B9` | amps | all | `COROLLA_LEFT_COUPLING_CLU` |
| Rear axle coupling clutch current | 22 | DID `100E` | `7B1`→`7B9` | amps | all | `COROLLA_REAR_AXLE_COUPLING` |
| Right coupling clutch current | 22 | DID `100E` | `7B1`→`7B9` | amps | all | `COROLLA_RIGHT_COUPLING_CLU` |
| Front axle coupling clutch position sensor status | 22 | DID `100F` | `7B1`→`7B9` | offon | all | `COROLLA_FRONT_AXLE_COUPLING_CLU` |
| Rear axle coupling clutch position sensor status | 22 | DID `100F` | `7B1`→`7B9` | offon | all | `COROLLA_REAR_AXLE_COUPLING_CLU_POS` |
| Boosting converter temperature, lower | 22 | DID `10A7` | `7D2`→`7DA` | celsius | 2023–2021 | `COROLLA_BOOSTING_CONV_T_LO` |
| Boosting converter temperature, upper | 22 | DID `10A7` | `7D2`→`7DA` | celsius | 2023–2021 | `COROLLA_BOOSTING_CONV_T_HI` |
| DC-DC converter output current | 22 | DID `111C` | `7D2`→`7DA` | amps | all | `COROLLA_DC_DC_CONV_OUTPUT` |
| Lock up state | 22 | DID `1620` | `700`→`708` | offon | 2027–2019 | `COROLLA_AT_LOCK_UP_STATE` |
| Gear | 22 | DID `1621` | `700`→`708` | scalar | all | `COROLLA_GEAR_700` |
| Transmission shift state ratio | 22 | DID `1622` | `700`→`708` | scalar | 2027–2019 | `COROLLA_TRANS_SHIFT_ST_RAT` |
| Transmission shift state ratio | 22 | DID `1622` | `701`→`709` | scalar | 2023–2019 | `COROLLA_TRANS_SHIFT_ST_RAT_701` |
| Transmission fluid temperature, pan var.3 | 22 | DID `1627` | `700`→`708` | celsius | 2027–2019 | `COROLLA_ATF_T_PAN_V3` |
| Transmission fluid post-converter temperature, variant 3 | 22 | DID `1628` | `700`→`708` | celsius | all | `COROLLA_TRANS_FLUID_POST_T_3` |
| Transmission belt clamping force sensor | 22 | DID `162A` | `701`→`709` | unknown | 2023–2019 | `COROLLA_CVT_CLAMP_P` |

### Movement (50)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Accelerator pedal position 1 | 21 | LocalId `01` | `7E2`→`7EA` | percent | all | `COROLLA_ACCEL_PEDAL_POS_1` |
| Accelerator pedal position 2 | 21 | LocalId `01` | `7E2`→`7EA` | percent | all | `COROLLA_ACCEL_PEDAL_POS_2` |
| Engine speed | 21 | LocalId `01` | `7E0`→`7E8` | rpm | ?–2008 | `COROLLA_ENGINE_SPEED_V3` |
| Engine speed | 21 | LocalId `01` | `7E0`→`7E8` | rpm | 2018–2010 | `COROLLA_ENGINE_SPEED_V2` |
| Engine speed | 21 | LocalId `01` | `7E0`→`7E8` | rpm | 2026–2020 | `COROLLA_ENGINE_SPEED` |
| Engine speed_7e2 | 21 | LocalId `01` | `7E2`→`7EA` | rpm | all | `COROLLA_RPM_7E2` |
| Vehicle speed | 21 | LocalId `01` | `7E0`→`7E8` | kilometersPerHour | ?–2008 | `COROLLA_VEHICLE_SPEED_V3` |
| Vehicle speed | 21 | LocalId `01` | `7E0`→`7E8` | kilometersPerHour | 2018–2010 | `COROLLA_VEHICLE_SPEED_V2` |
| Vehicle speed | 21 | LocalId `01` | `7E0`→`7E8` | kilometersPerHour | 2026–2020 | `COROLLA_VEHICLE_SPEED` |
| Vehicle speed_7e2 | 21 | LocalId `01` | `7E2`→`7EA` | kilometersPerHour | all | `COROLLA_VSS_7E2` |
| Front left wheel speed | 21 | LocalId `03` | `7B0`→`7B8` | kilometersPerHour | 2018–2007 | `COROLLA_TIRE_FL_SPD` |
| Front right wheel speed | 21 | LocalId `03` | `7B0`→`7B8` | kilometersPerHour | 2018–2007 | `COROLLA_TIRE_FR_SPD` |
| Rear left wheel speed | 21 | LocalId `03` | `7B0`→`7B8` | kilometersPerHour | 2018–2007 | `COROLLA_TIRE_RL_SPD` |
| Rear right wheel speed | 21 | LocalId `03` | `7B0`→`7B8` | kilometersPerHour | 2018–2007 | `COROLLA_TIRE_RR_SPD` |
| Speed | 21 | LocalId `21` | `7C0`→`7C8` | kilometersPerHour | 2018–2008 | `COROLLA_VSS` |
| Vehicle speed, 7B0 | 21 | LocalId `21` | `7B0`→`7B8` | kilometersPerHour | 2023–2008 | `COROLLA_VEHICLE_SPEED_7B0` |
| Accelerator fully close learn 1 | 21 | LocalId `41` | `7E0`→`7E8` | degrees | 2026–2008 | `COROLLA_ACCEL_FULLY_CLOSE_1` |
| Accelerator fully close learn 2 | 21 | LocalId `41` | `7E0`→`7E8` | degrees | 2026–2008 | `COROLLA_ACCEL_FULLY_CLOSE_2` |
| Accelerator idle position on | 21 | LocalId `41` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_ACCEL_IDLE_POS_ON` |
| Accelerator position | 21 | LocalId `41` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_ACCEL_POS` |
| Accelerator sensor out, number 1 | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_ACCEL_SENS_OUT_1` |
| Accelerator sensor out, number 2 | 21 | LocalId `41` | `7E0`→`7E8` | volts | 2026–2008 | `COROLLA_ACCEL_SENS_OUT_2` |
| Front left wheel acceleration | 21 | LocalId `42` | `7B0`→`7B8` | metersPerSecondSquared | 2023–2008 | `COROLLA_FL_WHEEL_ACCELERATION` |
| Front right wheel acceleration | 21 | LocalId `42` | `7B0`→`7B8` | metersPerSecondSquared | 2023–2008 | `COROLLA_FR_WHEEL_ACCELERATION` |
| Rear left wheel acceleration | 21 | LocalId `42` | `7B0`→`7B8` | metersPerSecondSquared | 2023–2008 | `COROLLA_RL_WHEEL_ACCELERATION` |
| Rear right wheel acceleration | 21 | LocalId `42` | `7B0`→`7B8` | metersPerSecondSquared | 2023–2008 | `COROLLA_RR_WHEEL_ACCELERATION` |
| Compressor speed | 21 | LocalId `49` | `7C4`→`7CC` | rpm | 2023–2021 | `COROLLA_COMP_SPD` |
| High voltage, target engine speed | 21 | LocalId `49` | `7E0`→`7E8` | rpm | 2023–2008 | `COROLLA_HIGH_V_TGT_RPM` |
| Compressor, target speed | 21 | LocalId `4A` | `7C4`→`7CC` | rpm | 2023–2021 | `COROLLA_COMP_TGT_SPD` |
| Minimum engine speed | 21 | LocalId `52` | `7E0`→`7E8` | rpm | 2026–2010 | `COROLLA_MIN_RPM` |
| Average engine speed of all cylinders | 21 | LocalId `54` | `7E0`→`7E8` | rpm | all | `COROLLA_AV_RPM_ALL_CYL` |
| Engine speed of cylinder 1 | 21 | LocalId `54` | `7E0`→`7E8` | rpm | all | `COROLLA_RPM_CYL_1` |
| Engine speed of cylinder 2 | 21 | LocalId `54` | `7E0`→`7E8` | rpm | all | `COROLLA_RPM_CYL_2` |
| Engine speed of cylinder 3 | 21 | LocalId `54` | `7E0`→`7E8` | rpm | all | `COROLLA_RPM_CYL_3` |
| Engine speed of cylinder 4 | 21 | LocalId `54` | `7E0`→`7E8` | rpm | all | `COROLLA_RPM_CYL_4` |
| Front left wheel speed open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_FL_WHEEL_SPEED_OPEN` |
| Front right wheel speed open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_FR_WHEEL_SPEED_OPEN` |
| Rear left wheel speed open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_RL_WHEEL_SPEED_OPEN` |
| Rear right wheel speed open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_RR_WHEEL_SPEED_OPEN` |
| Cruise control speed | 21 | LocalId `D3` | `7E0`→`7E8` | kilometersPerHour | 2010–2008 | `COROLLA_CRUISE_CTRL_SPD` |
| Front left wheel speed | 22 | DID `1075` | `7D2`→`7DA` | kilometersPerHour | 2025–2021 | `COROLLA_FL_WHEEL_VSS` |
| Front right wheel speed | 22 | DID `1075` | `7D2`→`7DA` | kilometersPerHour | 2025–2021 | `COROLLA_FR_WHEEL_VSS` |
| Intercooler water pump speed, raw count | 22 | DID `1075` | `700`→`708` | scalar | all | `COROLLA_IWP_SPEED` |
| Rear left wheel speed | 22 | DID `1075` | `7D2`→`7DA` | kilometersPerHour | 2025–2021 | `COROLLA_RL_WHEEL_VSS` |
| Rear right wheel speed | 22 | DID `1075` | `7D2`→`7DA` | kilometersPerHour | 2025–2021 | `COROLLA_RR_WHEEL_VSS` |
| NC1 speed | 22 | DID `1614` | `701`→`709` | rpm | 2023–2019 | `COROLLA_NC1_SPD` |
| Transmission speed sensor NSS | 22 | DID `1616` | `701`→`709` | rpm | 2023–2019 | `COROLLA_NSS_SPD` |
| NO speed | 22 | DID `1618` | `701`→`709` | rpm | 2023–2019 | `COROLLA_NO_SPD` |
| NT speed | 22 | DID `161A` | `701`→`709` | rpm | 2023–2019 | `COROLLA_NT_SPD` |
| Vehicle speed | 22 | DID `1F0D` | `7D2`→`7DA` | kilometersPerHour | 2025–2021 | `COROLLA_VSS_V2` |

### Control (48)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Parking brake | 21 | LocalId `1F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_PARKING_BRAKE_SW` |
| Communication with brake | 21 | LocalId `24` | `7E0`→`7E8` | offon | 2023–2008 | `COROLLA_COMMUNICATION_WITH_BRAKE` |
| A/C compressor | 21 | LocalId `25` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_A_C_COMPRESSOR` |
| Cruise control live brake cancel | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_CRUISE_CONTROL_LIVE_BRAKE_CANCEL_SWITCH` |
| Electrical load signal 1 | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_ELECTRICAL_LOAD_SIGNAL_1` |
| Electrical load signal 2 | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_ELECTRICAL_LOAD_SIGNAL_2` |
| Neutral position | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_NEUTRAL_POSITION_SW_SIGNAL` |
| Pattern switch | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_PATTERN_SWITCH_PWR_M` |
| Power steering | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_POWER_STEERING_SIGNAL` |
| Shift SW status, drive | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_SHIFT_SW_STATUS_D_RANGE` |
| Shift SW status, neutral | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_SHIFT_SW_STATUS_N_RANGE` |
| Shift SW status, parking | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_SHIFT_SW_STATUS_P_RANGE` |
| Shift SW status, reverse | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_SHIFT_SW_STATUS_R_RANGE` |
| Sports mode selection | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_SPORTS_MODE_SELECTION_SW` |
| Sports shift down | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_SPORTS_SHIFT_DOWN_SW` |
| Sports shift up | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_SPORTS_SHIFT_UP_SW` |
| Starter control | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_STARTER_CONTROL` |
| Starter signal | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_STARTER_SIGNAL` |
| TC | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_TC_TERMINAL` |
| Anti-lock braking system warning light | 21 | LocalId `3D` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_ABS_WARN` |
| Brake warning light | 21 | LocalId `3D` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_BRAKE_WARN` |
| Buzzer | 21 | LocalId `3D` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_BUZZER` |
| Electronic control brake warning light | 21 | LocalId `3D` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_ECB_WARN` |
| Slip indicator light | 21 | LocalId `3D` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_SLIP_WARN` |
| Ignition trigger count | 21 | LocalId `45` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_IGNITION_TRIG_CNT` |
| Steering wheel angle | 21 | LocalId `47` | `7B0`→`7B8` | degrees | 2018–2008 | `COROLLA_STEER_ANGLE` |
| Parking brake | 21 | LocalId `62` | `7D0`→`7D8` | offon | 2023–2016 | `COROLLA_PARKING_BRAKE` |
| Key remind sound | 21 | LocalId `A1` | `7C0`→`7C8` | scalar | 2018–2008 | `COROLLA_KEY_REMIND_SOUND` |
| Master cylinder torque | 21 | LocalId `C3` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_MC_TQ` |
| Regenerative brake torque | 21 | LocalId `C3` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_REGEN_TQ` |
| Regenerative brake torque requested | 21 | LocalId `C3` | `7E2`→`7EA` | newtonMeters | all | `COROLLA_REGEN_TQ_REQ` |
| Accelerator pedal position | 21 | LocalId `C4` | `7E2`→`7EA` | percent | all | `COROLLA_APP` |
| Cruise control active | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_CRUISE` |
| Cruise control cancel switch | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_CANCEL` |
| Cruise control indicator | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_CRUISE_IND` |
| Cruise control main switch | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_CRUISE_MAIN` |
| Cruise control ready | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_CRUISE_READY` |
| Cruise control resume switch | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_RES_ACC` |
| Cruise control set speed | 21 | LocalId `D3` | `7E2`→`7EA` | kilometersPerHour | all | `COROLLA_CRUISE_SPD` |
| Cruise control set switch | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_SET_COAST` |
| Cruise control throttle opening | 21 | LocalId `D3` | `7E2`→`7EA` | percent | all | `COROLLA_CRUISE_THROTTLE` |
| Stop light switch 1, main processor | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_STOP_SW1_MAIN` |
| Stop light switch 1, sub processor | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_STOP_SW1_SUB` |
| Stop light switch 2, sub processor | 21 | LocalId `D3` | `7E2`→`7EA` | offon | all | `COROLLA_STOP_SW2_SUB` |
| Steering angle | 22 | DID `1004` | `7B3`→`7BB` | degrees | 2027–? | `COROLLA_STEERING_ANGLE` |
| Accelerator pedal | 22 | DID `1059` | `700`→`708` | percent | 2027–2019 | `COROLLA_ACCEL_PEDAL` |
| Accelerator pedal, position 1 | 22 | DID `1F49` | `7D2`→`7DA` | percent | 2025–2021 | `COROLLA_ACC_PEDAL_POS_1` |
| Accelerator pedal, position 2 | 22 | DID `1F4A` | `7D2`→`7DA` | percent | 2025–2021 | `COROLLA_ACC_PEDAL_POS_2` |

### DTCs (44)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| 2nd air monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_2ND_AIR_MONITOR_AVAIL_V2` |
| 2nd air monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_2ND_AIR_MONITOR_AVAIL` |
| 2nd air monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_2ND_AIR_MONITOR_INCMPL_V2` |
| 2nd air monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_2ND_AIR_MONITOR_INCMPL` |
| A/C monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_A_C_MONITOR_AVAIL_V2` |
| A/C monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_A_C_MONITOR_AVAIL` |
| A/C monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_A_C_MONITOR_INCMPL_V2` |
| A/C monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_A_C_MONITOR_INCMPL` |
| Catalyst monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_CATALYST_MONITOR_AVAIL_V2` |
| Catalyst monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_CATALYST_MONITOR_AVAIL` |
| Catalyst monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_CATALYST_MONITOR_INCMPL_V2` |
| Catalyst monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_CATALYST_MONITOR_INCMPL` |
| Complete parts monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_COMPLETE_PARTS_MONITOR_AVAIL_V2` |
| Complete parts monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_COMPLETE_PARTS_MONITOR_AVAIL` |
| EGR/VVT monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_EGR_VVT_MONITOR_AVAIL_V2` |
| EGR/VVT monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_EGR_VVT_MONITOR_AVAIL` |
| EGR/VVT monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_EGR_VVT_MONITOR_INCMPL_V2` |
| EGR/VVT monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_EGR_VVT_MONITOR_INCMPL` |
| EVAP monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_EVAP_MONITOR_AVAIL_V2` |
| EVAP monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_EVAP_MONITOR_AVAIL` |
| EVAP monitor_icmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_EVAP_MONITOR_ICMPL_V2` |
| EVAP monitor_icmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_EVAP_MONITOR_ICMPL` |
| Fuel system monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_FUEL_SYSTEM_MONITOR_AVAIL_V2` |
| Fuel system monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_FUEL_SYSTEM_MONITOR_AVAIL` |
| Heated catalyst monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_HEATED_CATALYST_MONITOR_AVAIL_V2` |
| Heated catalyst monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_HEATED_CATALYST_MONITOR_AVAIL` |
| Heated catalyst monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_HEATED_CATALYST_MONITOR_INCMPL_V2` |
| Heated catalyst monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_HEATED_CATALYST_MONITOR_INCMPL` |
| MIL | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_MIL` |
| MIL ON run distance | 21 | LocalId `06` | `7E0`→`7E8` | kilometers | ?–2008 | `COROLLA_MILON_RUN_DISTANCE_V2` |
| MIL ON run distance | 21 | LocalId `06` | `7E0`→`7E8` | kilometers | 2026–2010 | `COROLLA_MILON_RUN_DISTANCE` |
| Misfire monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_MISFIRE_MONITOR_AVAIL_V2` |
| Misfire monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_MISFIRE_MONITOR_AVAIL` |
| Number of emission DTC | 21 | LocalId `06` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_NUMBER_OF_EMISSION_DTC` |
| O2S heater monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_O2S_A_FS_HEATER_MONITOR_AVAIL_V2` |
| O2S heater monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_O2S_A_FS_HEATER_MONITOR_AVAIL` |
| O2S heater monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_O2S_A_FS_HEATER_MONITOR_INCMPL_V2` |
| O2S heater monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_O2S_A_FS_HEATER_MONITOR_INCMPL` |
| O2S monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_O2S_A_FS_MONITOR_AVAIL_V2` |
| O2S monitor_avail | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_O2S_A_FS_MONITOR_AVAIL` |
| O2S monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | ?–2008 | `COROLLA_O2S_A_FS_MONITOR_INCMPL_V2` |
| O2S monitor_incmpl | 21 | LocalId `06` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_O2S_A_FS_MONITOR_INCMPL` |
| Running time from MIL ON | 21 | LocalId `06` | `7E0`→`7E8` | minutes | ?–2008 | `COROLLA_RUNNING_TIME_FROM_MIL_ON_V2` |
| Running time from MIL ON | 21 | LocalId `06` | `7E0`→`7E8` | minutes | 2026–2010 | `COROLLA_RUNNING_TIME_FROM_MIL_ON` |

### Tires (42)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Wheel cylinder pressure | 21 | LocalId `07` | `7B0`→`7B8` | volts | all | `COROLLA_WHEEL_CYLINDER_PRESSURE` |
| Tire pressure 1, set 2 | 21 | LocalId `15` | `750`→`758` | bars | all | `COROLLA_TIRE_P_1_SET_2` |
| Tire pressure 2, set 2 | 21 | LocalId `15` | `750`→`758` | bars | all | `COROLLA_TIRE_P_2_SET_2` |
| Tire pressure 3, set 2 | 21 | LocalId `15` | `750`→`758` | bars | all | `COROLLA_TIRE_P_3_SET_2` |
| Tire pressure 4, set 2 | 21 | LocalId `15` | `750`→`758` | bars | all | `COROLLA_TIRE_P_4_SET_2` |
| Tire pressure 5, set 2 | 21 | LocalId `15` | `750`→`758` | bars | all | `COROLLA_TIRE_P_5_SET_2` |
| Front left tire temperature | 21 | LocalId `16` | `750`→`758` | celsius | 2026–2013 | `COROLLA_TIRE_T_FL` |
| Front right tire temperature | 21 | LocalId `16` | `750`→`758` | celsius | 2026–2013 | `COROLLA_TIRE_T_FR` |
| Rear left tire temperature | 21 | LocalId `16` | `750`→`758` | celsius | 2026–2013 | `COROLLA_TIRE_T_RL` |
| Rear right tire temperature | 21 | LocalId `16` | `750`→`758` | celsius | 2026–2013 | `COROLLA_TIRE_T_RR` |
| Spare tire temperature | 21 | LocalId `16` | `750`→`758` | celsius | 2026–2013 | `COROLLA_TIRE_T_SPARE` |
| Front left tire pressure | 21 | LocalId `30` | `750`→`758` | bars | 2026–2013 | `COROLLA_TIRE_P_FL` |
| Front right tire pressure | 21 | LocalId `30` | `750`→`758` | bars | 2026–2013 | `COROLLA_TIRE_P_FR` |
| Rear left tire pressure | 21 | LocalId `30` | `750`→`758` | bars | 2026–2013 | `COROLLA_TIRE_P_RL` |
| Rear right tire pressure | 21 | LocalId `30` | `750`→`758` | bars | 2026–2013 | `COROLLA_TIRE_P_RR` |
| Spare tire pressure | 21 | LocalId `30` | `750`→`758` | bars | 2026–2013 | `COROLLA_TIRE_P_SPARE` |
| Front left wheel ABS status | 21 | LocalId `5F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_FL_WHEEL_ABS_CTRL` |
| Front right wheel ABS status | 21 | LocalId `5F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_FR_WHEEL_ABS_CTRL` |
| Rear left wheel ABS status | 21 | LocalId `5F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_RL_WHEEL_ABS_CTRL` |
| Rear left wheel electronic brake force distribution status | 21 | LocalId `5F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_RL_WHEEL_EBD_CTRL` |
| Rear right wheel ABS status | 21 | LocalId `5F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_RR_WHEEL_ABS_CTRL` |
| Rear right wheel electronic brake force distribution status | 21 | LocalId `5F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_RR_WHEEL_EBD_CTRL` |
| Front right wheel cylinder open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_FR_WHEEL_CYLINDER_OPEN` |
| Torque converter turbine wheel speed | 21 | LocalId `DA` | `7E1`→`7E9` | rpm | all | `COROLLA_TQ_CONV_TURBINE_WHL` |
| Front left wheel speed | 22 | DID `1003` | `7B1`→`7B9` | kilometersPerHour | all | `COROLLA_FL_WHL_SPD` |
| Front right wheel speed | 22 | DID `1003` | `7B1`→`7B9` | kilometersPerHour | all | `COROLLA_FR_WHL_SPD` |
| Rear left wheel speed | 22 | DID `1003` | `7B1`→`7B9` | kilometersPerHour | all | `COROLLA_RL_WHL_SPD` |
| Rear right wheel speed | 22 | DID `1003` | `7B1`→`7B9` | kilometersPerHour | all | `COROLLA_RR_WHL_SPD` |
| Spare tire temperature | 22 | DID `1004` | `750`→`758` | celsius | 2027–2022 | `COROLLA_TT_SPARE` |
| Tire sensor 1 temperature | 22 | DID `1004` | `750`→`758` | celsius | 2027–2022 | `COROLLA_TT_FL` |
| Tire sensor 2 temperature | 22 | DID `1004` | `750`→`758` | celsius | 2027–2022 | `COROLLA_TT_FR` |
| Tire sensor 3 temperature | 22 | DID `1004` | `750`→`758` | celsius | 2027–2022 | `COROLLA_TT_RL` |
| Tire sensor 4 temperature | 22 | DID `1004` | `750`→`758` | celsius | 2027–2022 | `COROLLA_TT_RR` |
| Spare tire pressure | 22 | DID `1005` | `750`→`758` | bars | 2027–2022 | `COROLLA_TP_SPARE` |
| Tire sensor 1 pressure | 22 | DID `1005` | `750`→`758` | bars | 2027–2022 | `COROLLA_TP_FL` |
| Tire sensor 2 pressure | 22 | DID `1005` | `750`→`758` | bars | 2027–2022 | `COROLLA_TP_FR` |
| Tire sensor 3 pressure | 22 | DID `1005` | `750`→`758` | bars | 2027–2022 | `COROLLA_TP_RL` |
| Tire sensor 4 pressure | 22 | DID `1005` | `750`→`758` | bars | 2027–2022 | `COROLLA_TP_RR` |
| Tire 1 position | 22 | DID `2021` | `750`→`758` |  | 2027–2022 | `COROLLA_TID_1` |
| Tire 2 position | 22 | DID `2021` | `750`→`758` |  | 2027–2022 | `COROLLA_TID_2` |
| Tire 3 position | 22 | DID `2021` | `750`→`758` |  | 2027–2022 | `COROLLA_TID_3` |
| Tire 4 position | 22 | DID `2021` | `750`→`758` |  | 2027–2022 | `COROLLA_TID_4` |

### Fuel (37)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Target air-fuel ratio | 21 | LocalId `04` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_TARGET_AIR_FUEL_RATIO` |
| Fuel level | 21 | LocalId `29` | `7C0`→`7C8` | liters | 2018–2007 | `COROLLA_FLI_VOL` |
| Fuel cut | 21 | LocalId `37` | `7E0`→`7E8` | offon | 2026–2010 | `COROLLA_FUEL_CUT_7E0` |
| Fuel pump/speed status on | 21 | LocalId `39` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_FUEL_PMP_SPD_STAT_ON` |
| Fuel cut time | 21 | LocalId `52` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_FUEL_CUT_TIME` |
| Fuel cut | 21 | LocalId `E6` | `7E0`→`7E8` | offon | 2010–2008 | `COROLLA_FUEL_CUT` |
| Fuel injection timing | 21 | LocalId `F3` | `7E0`→`7E8` | milliseconds | 2023–2008 | `COROLLA_FUEL_INJ_TIM` |
| Fuel remaining | 22 | DID `1022` | `7C0`→`7C8` | liters | 2027–2019 | `COROLLA_FLV` |
| Fuel pump duty ratio | 22 | DID `106A` | `700`→`708` | kilopascal | 2027–2019 | `COROLLA_FUEL_PUMP_DUTY_RATIO` |
| Low fuel pressure sensor | 22 | DID `10CD` | `700`→`708` | kilopascal | 2027–2018 | `COROLLA_LFPS` |
| Fuel pressure 1 | 22 | DID `113C` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_1` |
| Fuel pressure 2 | 22 | DID `113C` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_2` |
| Fuel pressure 3 | 22 | DID `113C` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_3` |
| Fuel pressure 4 | 22 | DID `113C` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_4` |
| Fuel temperature 1 | 22 | DID `113E` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_1` |
| Fuel temperature 2 | 22 | DID `113E` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_2` |
| Fuel temperature 3 | 22 | DID `113E` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_3` |
| Fuel temperature 4 | 22 | DID `113E` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_4` |
| Fuel return temperature | 22 | DID `1141` | `700`→`708` | celsius | all | `COROLLA_FUEL_RETURN_T` |
| Fuel pressure 1 | 22 | DID `11C4` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_1_700` |
| Fuel pressure 2 | 22 | DID `11C4` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_2_700` |
| Fuel pressure 3 | 22 | DID `11C4` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_3_700` |
| Fuel pressure 4 | 22 | DID `11C4` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_4_700` |
| Fuel pressure 5 | 22 | DID `11C4` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_5` |
| Fuel pressure 6 | 22 | DID `11C4` | `700`→`708` | kilopascal | all | `COROLLA_FUEL_P_6` |
| Fuel temperature 1 | 22 | DID `11C5` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_1_700` |
| Fuel temperature 2 | 22 | DID `11C5` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_2_700` |
| Fuel temperature 3 | 22 | DID `11C5` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_3_700` |
| Fuel temperature 4 | 22 | DID `11C5` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_4_700` |
| Fuel temperature 5 | 22 | DID `11C5` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_5` |
| Fuel temperature 6 | 22 | DID `11C5` | `700`→`708` | celsius | all | `COROLLA_FUEL_T_6` |
| Fuel level | 22 | DID `1F2F` | `700`→`708` | percent | 2027–2018 | `COROLLA_FLI` |
| High fuel pressure, actual | 22 | DID `1F6D` | `700`→`708` | kilopascal | 2027–2019 | `COROLLA_HFP_ACTUAL` |
| High fuel pressure, target | 22 | DID `1F6D` | `700`→`708` | kilopascal | 2027–2019 | `COROLLA_HFP_TARGET` |
| Low fuel pressure | 22 | DID `1F6D` | `700`→`708` | kilopascal | 2027–2019 | `COROLLA_LOW_FUEL_PRESSURE` |
| Engine fuel rate | 22 | DID `F19D` | `700`→`708` | gramsPerSecond | all | `COROLLA_ENG_FUEL_RATE` |
| Vehicle fuel rate | 22 | DID `F19D` | `700`→`708` | gramsPerSecond | all | `COROLLA_VEH_FUEL_RATE` |

### Climate (19)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Cabin temperature | 21 | LocalId `21` | `7C4`→`7CC` | celsius | 2026–2013 | `COROLLA_CABIN_T` |
| Ambient air temperature | 21 | LocalId `22` | `7C4`→`7CC` | celsius | 2026–2008 | `COROLLA_AAT_7C4` |
| Communication with HV | 21 | LocalId `24` | `7E0`→`7E8` | offon | 2023–2008 | `COROLLA_COMMUNICATION_WITH_HV` |
| Communication with air conditioner | 21 | LocalId `24` | `7E0`→`7E8` | offon | 2023–2008 | `COROLLA_COMM_WITH_AIR_CONDITIONER` |
| Communication with valvematic | 21 | LocalId `24` | `7E0`→`7E8` | scalar | 2023–2008 | `COROLLA_COMM_WITH_VALVEMATIC_COMM` |
| Solar sensor, driver side | 21 | LocalId `24` | `7C4`→`7CC` | scalar | 2018–2013 | `COROLLA_SOLAR_DRIVER` |
| Set temperature, driver side | 21 | LocalId `29` | `7C4`→`7CC` | celsius | 2017–2013 | `COROLLA_T_DRIVER` |
| Blower motor speed level | 21 | LocalId `3C` | `7C4`→`7CC` | scalar | 2026–2013 | `COROLLA_BLOWER_MOTOR_SPEED_LEVEL` |
| Adjusted ambient temperature | 21 | LocalId `3D` | `7C4`→`7CC` | celsius | 2026–2008 | `COROLLA_ADJUSTED_AMBIENT_T` |
| Air outlet servo actual pulse, driver | 21 | LocalId `43` | `7C4`→`7CC` | scalar | 2026–2013 | `COROLLA_AIR_OUTLET_SERVO_ACTU_PULSE_D` |
| Air outlet servo pulse, driver | 21 | LocalId `43` | `7C4`→`7CC` | scalar | 2026–2013 | `COROLLA_AIR_OUTLET_SERVO_PULSE_D` |
| Air inlet damper actual pulse | 21 | LocalId `44` | `7C4`→`7CC` | scalar | 2026–2013 | `COROLLA_AIR_INLET_DAMPER_ACTUAL_PULSE` |
| Air inlet damper target pulse | 21 | LocalId `44` | `7C4`→`7CC` | scalar | 2026–2013 | `COROLLA_AIR_INLET_DAMPER_TARGET_PULSE` |
| Evaporator fin thermistor | 21 | LocalId `4B` | `7C4`→`7CC` | celsius | 2026–2008 | `COROLLA_EVAP_FIN_THERMISTOR` |
| Air conditioning inverter gate | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_AC_GATE` |
| Air conditioning power consumption | 21 | LocalId `C4` | `7E2`→`7EA` | kilowatts | all | `COROLLA_AC_PWR` |
| Air conditioning requested | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_AC_REQ` |
| Climate control engine run requested | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_HVAC_REQ` |
| Ambient temperature | 22 | DID `1F46` | `700`→`708` | celsius | 2027–2019 | `COROLLA_AMBIENT_T` |

### Orientation (13)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Deceleration | 21 | LocalId `05` | `7B0`→`7B8` | metersPerSecondSquared | 2023–2010 | `COROLLA_DECEL` |
| Deceleration 2 | 21 | LocalId `05` | `7B0`→`7B8` | metersPerSecondSquared | 2023–2010 | `COROLLA_DECEL_2` |
| Yaw rate, sensor 1 | 21 | LocalId `06` | `7B0`→`7B8` | scalar | 2023–2010 | `COROLLA_YAW_1` |
| Yaw rate, sensor 2 | 21 | LocalId `06` | `7B0`→`7B8` | scalar | 2023–2010 | `COROLLA_YAW_2` |
| Zero point of deceleration | 21 | LocalId `46` | `7B0`→`7B8` | gravity | 2018–2010 | `COROLLA_ZP_DEC` |
| Zero point of deceleration 2 | 21 | LocalId `46` | `7B0`→`7B8` | gravity | 2018–2010 | `COROLLA_ZP_DEC2` |
| Zero point of yaw rate | 21 | LocalId `46` | `7B0`→`7B8` | scalar | 2018–2010 | `COROLLA_ZP_YAW` |
| Lateral g | 21 | LocalId `47` | `7B0`→`7B8` | gravity | 2018–2008 | `COROLLA_LAT_G` |
| Longitudinal g | 21 | LocalId `47` | `7B0`→`7B8` | gravity | 2018–2008 | `COROLLA_LNG_G` |
| Yaw rate value | 21 | LocalId `47` | `7B0`→`7B8` | degrees | 2018–2008 | `COROLLA_YAW_RATE` |
| Zero point of yaw rate | 21 | LocalId `A1` | `7B0`→`7B8` | scalar | 2012–2010 | `COROLLA_ZERO_POINT_OF_YAW_RATE` |
| Deceleration open | 21 | LocalId `BE` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_DECELERATION_OPEN` |
| Yaw rate open error? | 21 | LocalId `BE` | `7B0`→`7B8` | noyes | 2018–2008 | `COROLLA_YAW_RATE_OPEN` |

### Trips (12)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| DTC clear run distance | 21 | LocalId `01` | `7E2`→`7EA` | kilometers | all | `COROLLA_DTC_CLEAR_RUN_DIST` |
| Odometer | 21 | LocalId `28` | `7E0`→`7E8` | kilometers | 2026–2019 | `COROLLA_ODO` |
| Previous trip distance | 21 | LocalId `51` | `7E0`→`7E8` | kilometers | 2026–2010 | `COROLLA_PREV_TRIP_DST` |
| Odometer unit | 22 | DID `0103` | `700`→`708` |  | 2027–2019 | `COROLLA_ENG_ODO_UNIT` |
| Odometer unit | 22 | DID `0103` | `701`→`709` |  | 2023–2019 | `COROLLA_ODO_V5_UNIT` |
| Odometer unit | 22 | DID `0103` | `747`→`74F` |  | 2025–2023 | `COROLLA_ODO_V6_UNIT` |
| Odometer unit | 22 | DID `0103` | `7D2`→`7DA` |  | 2025–2021 | `COROLLA_ODO_V2_V2_UNIT` |
| Odometer, in the cluster's unit | 22 | DID `0103` | `700`→`708` | scalar | 2027–2019 | `COROLLA_ENG_ODO_RAW` |
| Odometer, in the cluster's unit | 22 | DID `0103` | `701`→`709` | scalar | 2023–2019 | `COROLLA_ODO_V5_RAW` |
| Odometer, in the cluster's unit | 22 | DID `0103` | `747`→`74F` | scalar | 2025–2023 | `COROLLA_ODO_V6_RAW` |
| Odometer, in the cluster's unit | 22 | DID `0103` | `7D2`→`7DA` | scalar | 2025–2021 | `COROLLA_ODO_V2_V2_RAW` |
| Total distance | 22 | DID `0103` | `7B1`→`7B9` | scalar | all | `COROLLA_TOT_DIST` |

### Lights (9)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Check engine SW | 21 | LocalId `12` | `7C0`→`7C8` | offon | 2018–2008 | `COROLLA_CHECK_ENGINE_LIGHT` |
| Oil pressure switch | 21 | LocalId `12` | `7C0`→`7C8` | offon | 2018–2008 | `COROLLA_EOP_LIGHT` |
| P-seatbelt buckle SW | 21 | LocalId `12` | `7C0`→`7C8` | offon | 2018–2008 | `COROLLA_P_SEATBELT_BUCKLE_LIGHT` |
| Tail cancel SW | 21 | LocalId `12` | `7C0`→`7C8` | offon | 2018–2008 | `COROLLA_TAIL_CANCEL_LIGHT` |
| Stop light | 21 | LocalId `1F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_STOP_LIGHT_SW` |
| Stop light | 21 | LocalId `25` | `7E0`→`7E8` | scalar | 2026–2010 | `COROLLA_STOP_LIGHT_SWITCH` |
| Stop light relay | 21 | LocalId `3C` | `7B0`→`7B8` | offon | 2023–2011 | `COROLLA_STOP_LIGHT_RELAY` |
| Rheostat | 21 | LocalId `68` | `7C0`→`7C8` | scalar | 2018–2008 | `COROLLA_RHEOSTAT` |
| Hazard switch history | 21 | LocalId `BC` | `7B0`→`7B8` |  | 2023–2015 | `COROLLA_HAZARD_SWITCH_HISTORY` |

### Control.Traction (7)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Front left wheel vehicle stability control status | 21 | LocalId `5A` | `7B0`→`7B8` | offon | 2018–2010 | `COROLLA_FL_WHEEL_VSC_CTRL` |
| Front right wheel vehicle stability control status | 21 | LocalId `5A` | `7B0`→`7B8` | offon | 2018–2010 | `COROLLA_FR_WHEEL_VSC_CTRL` |
| Rear left wheel vehicle stability control status | 21 | LocalId `5A` | `7B0`→`7B8` | offon | 2018–2010 | `COROLLA_RL_WHEEL_VSC_CTRL` |
| Rear right wheel vehicle stability control status | 21 | LocalId `5A` | `7B0`→`7B8` | offon | 2018–2010 | `COROLLA_RR_WHEEL_VSC_CTRL` |
| Traction control, brake status | 21 | LocalId `5A` | `7B0`→`7B8` | offon | 2018–2010 | `COROLLA_TRC_TRAC_BRAKE_CTRL` |
| Traction control, engine status | 21 | LocalId `5A` | `7B0`→`7B8` | offon | 2018–2010 | `COROLLA_TRC_TRAC_ENGINE_CTRL` |
| Traction control, status | 21 | LocalId `5A` | `7B0`→`7B8` | offon | 2018–2010 | `COROLLA_TRC_TRAC_CTRL` |

### Engine.Misfires (7)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| All cylinders misfire count | 21 | LocalId `45` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_ALL_CYLINDERS_MISFIRE_CNT` |
| Cylinder #1 misfire count | 21 | LocalId `45` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_CYL1_MISFIRE_CNT` |
| Cylinder #2 misfire count | 21 | LocalId `45` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_CYL2_MISFIRE_CNT` |
| Cylinder #3 misfire count | 21 | LocalId `45` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_CYL3_MISFIRE_CNT` |
| Cylinder #4 misfire count | 21 | LocalId `45` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_CYL4_MISFIRE_CNT` |
| Misfire load | 21 | LocalId `45` | `7E0`→`7E8` | scalar | 2026–2008 | `COROLLA_MISFIRE_LOAD_V2` |
| Misfire margin | 21 | LocalId `45` | `7E0`→`7E8` | percent | 2026–2008 | `COROLLA_MISFIRE_MARGIN_V2` |

### Seatbelts (6)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Buckle switch, left side | 21 | LocalId `04` | `780`→`788` | scalar | 2023–2013 | `COROLLA_BUCKLE_LS` |
| Buckle switch, right side | 21 | LocalId `04` | `780`→`788` | scalar | 2023–2013 | `COROLLA_BUCKLE_RS` |
| Seat belt beep, driver | 21 | LocalId `A7` | `7C0`→`7C8` | offon | 2018–2008 | `COROLLA_SEAT_BELT_BEEP_DRIVER` |
| Seat belt beep, passenger | 21 | LocalId `A7` | `7C0`→`7C8` | offon | 2018–2008 | `COROLLA_SEAT_BELT_BEEP_PASSENGER` |
| Seat belt beep, reminder | 21 | LocalId `A7` | `7C0`→`7C8` | offon | 2018–2008 | `COROLLA_SEAT_BELT_BEEP_REMINDER` |
| Reverse beep | 21 | LocalId `AC` | `7C0`→`7C8` | onoff | all | `COROLLA_REVERSE_BEEP` |

### ECU (5)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Main idle | 21 | LocalId `1D` | `7B0`→`7B8` | offon | 2015–2010 | `COROLLA_MAIN_IDLE_SW` |
| Reservoir warning | 21 | LocalId `1D` | `7B0`→`7B8` | offon | 2015–2010 | `COROLLA_RESERVOIR_WARNING_SW` |
| Brake assist status | 21 | LocalId `5F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_BA_CTRL` |
| Predictive brake assist status | 21 | LocalId `5F` | `7B0`→`7B8` | offon | 2018–2008 | `COROLLA_PBA_CTRL` |
| Inspection mode | 21 | LocalId `A6` | `7B0`→`7B8` | offon | 2018–2010 | `COROLLA_INSPECTION_MODE` |

### Engine.Catalyst (2)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Catalyst temperature, bank 1 sensor 1 | 22 | DID `1F3C` | `700`→`708` | celsius | 2027–2019 | `COROLLA_CAT_T_11` |
| Catalyst temperature, bank 1 sensor 2 | 22 | DID `1F3E` | `700`→`708` | celsius | 2027–2019 | `COROLLA_CAT_T_12` |

### Brakes (1)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Master cylinder sensor temperature | 22 | DID `1006` | `7B0`→`7B8` | celsius | all | `COROLLA_MASTER_CYL_TEMP` |

### Drivetrain (1)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Coupling temperature | 22 | DID `1026` | `7B1`→`7B9` | celsius | all | `COROLLA_COUPLING_TEMP` |

### Fluids (1)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Distance since oil change | 21 | LocalId `41` | `7C0`→`7C8` | kilometers | 2018–2008 | `COROLLA_OIL_CHANGE_ODO` |

### Electrical (1)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| B+ battery voltage | 22 | DID `1021` | `7C0`→`7C8` | volts | 2027–2019 | `COROLLA_BATTERY_VOLTAGE` |

### Cruise control (1)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Cruise control speed | 21 | LocalId `21` | `7E0`→`7E8` | kilometersPerHour | 2017–2007 | `COROLLA_CC_S` |

### Doors (1)

| Signal | Mode | ID | CAN req→resp | Unit | Years | OBDb id |
|---|---|---|---|---|---|---|
| Smart key | 21 | LocalId `C4` | `7E2`→`7EA` | offon | all | `COROLLA_SMART_KEY` |
