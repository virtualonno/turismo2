#ifndef CAR_PARTS_H
#define CAR_PARTS_H

#include "car_prep_entry.h"

/* Packed directory order differs from both CarRecord.fields and the
 * settings page order. Front and rear tires reference tables 24 and 25;
 * the front row also supplies the pair's table 26 reference. */
enum CarPartTable {
    CAR_TABLE_BRAKES = 0,
    CAR_TABLE_BRAKE_CONTROLLER = 1,
    CAR_TABLE_BODY = 2,
    CAR_TABLE_DIMENSIONS = 3,
    CAR_TABLE_WEIGHT_REDUCTION = 4,
    CAR_TABLE_RACING_MOD = 5,
    CAR_TABLE_ENGINE = 6,
    CAR_TABLE_PORT_POLISH = 7,
    CAR_TABLE_ENGINE_BALANCE = 8,
    CAR_TABLE_DISPLACEMENT = 9,
    CAR_TABLE_COMPUTER = 10,
    CAR_TABLE_NA_TUNING = 11,
    CAR_TABLE_TURBO = 12,
    CAR_TABLE_DRIVETRAIN = 13,
    CAR_TABLE_FLYWHEEL = 14,
    CAR_TABLE_CLUTCH = 15,
    CAR_TABLE_DRIVESHAFT = 16,
    CAR_TABLE_TRANSMISSION = 17,
    CAR_TABLE_SUSPENSION = 18,
    CAR_TABLE_INTERCOOLER = 19,
    CAR_TABLE_MUFFLER = 20,
    CAR_TABLE_LSD = 21,
    CAR_TABLE_FRONT_TIRE = 22,
    CAR_TABLE_REAR_TIRE = 23,
    CAR_TABLE_TIRE_PARAMS = 24,
    CAR_TABLE_TIRE_CURVE = 25,
    CAR_TABLE_TIRE_PAIR = 26,
    CAR_TABLE_ASC = 27,
    CAR_TABLE_TCS = 28
};

typedef struct { int car_id, price; unsigned char grade, data[3]; } BrakePart;
typedef struct { int car_id, price; unsigned char grade, data[7]; } BrakeControllerPart;
typedef struct { int words[6]; } BodyPart;
typedef struct { int words[5]; } DimensionsPart;
typedef struct { int car_id, price; unsigned char data[3], grade; } WeightReductionPart;
typedef struct { int car_id, price; unsigned int model_id; unsigned char data[2], grade, tail[13]; } RacingModPart;
typedef struct { int words[19]; } EnginePart;
typedef struct { int car_id, price; unsigned char grade, data[3]; } PortPolishPart;
typedef struct { int car_id, price; unsigned char grade, data[3]; } EngineBalancePart;
typedef struct { int car_id, price; unsigned char grade, data[3]; } DisplacementPart;
typedef struct { int car_id, price; unsigned char grade, data[3]; } ComputerPart;
typedef struct { int car_id, price; unsigned char grade, data[3]; } NaTuningPart;
typedef struct { int car_id, price; unsigned char grade, data[11]; } TurboPart;
typedef struct { int words[4]; } DrivetrainPart;
typedef struct { int car_id, price; unsigned char grade, data[3]; } FlywheelPart;
typedef struct { int car_id, price; unsigned char grade, data[7]; } ClutchPart;
typedef struct { int car_id, price; unsigned char grade, data[3]; } DriveshaftPart;
typedef struct { int car_id, price; unsigned char grade, data[27]; } TransmissionPart;
typedef struct { int car_id, price; unsigned char grade, data[67]; } SuspensionPart;
typedef struct { int car_id, price; unsigned char grade, data[3]; } IntercoolerPart;
typedef struct { int car_id, price; unsigned char grade, data[3]; } MufflerPart;
typedef struct { int car_id, price; unsigned char grade, data[23]; } LsdPart;
typedef struct { int car_id, price; unsigned short grade, params, curve, pair; } FrontTirePart;
typedef struct { int car_id; unsigned short grade, params, curve, reserved; } RearTirePart;
typedef struct { unsigned char data[4]; } TireParams;
typedef struct { unsigned char data[64]; } TireCurve;
typedef struct { unsigned char data[8]; } TirePairData;
typedef struct { int car_id, price; unsigned char grade, data[7]; } AscPart;
typedef struct { int car_id, price; unsigned char grade, data[7]; } TcsPart;

/* Indexed by the setting number passed to apply_car_part_selection. */
typedef struct {
    short suspension;
    short brakes;
    short brake_controller;
    short front_tire;
    short rear_tire;
    short reserved;
    short transmission;
    short clutch;
    short flywheel;
    short driveshaft;
    short computer;
    short port_polish;
    short engine_balance;
    short na_tuning;
    short displacement;
    short turbo;
    short intercooler;
    short muffler;
    short weight_reduction;
    short racing_mod;
    short asc;
    short tcs;
    short lsd;
    short body;
    short dimensions;
    short engine;
    short drivetrain;
} CarPartGrades;

typedef struct {
    CarRecord rec;
    unsigned char workspace[2308];
    SuspensionPart suspension[4];
    int suspension_id[4];
    BrakePart brakes[2];
    int brakes_id[2];
    BrakeControllerPart brake_controller[2];
    int brake_controller_id[2];
    FrontTirePart front_tire[10];
    int front_tire_id[10];
    TireParams front_tire_params[10];
    TireCurve front_tire_curve[10];
    TirePairData tire_pair[10];
    RearTirePart rear_tire[10];
    int rear_tire_id[10];
    TireParams rear_tire_params[10];
    TireCurve rear_tire_curve[10];
    TransmissionPart transmission[4];
    int transmission_id[4];
    ClutchPart clutch[4];
    int clutch_id[4];
    FlywheelPart flywheel[4];
    int flywheel_id[4];
    DriveshaftPart driveshaft[2];
    int driveshaft_id[2];
    ComputerPart computer[2];
    int computer_id[2];
    PortPolishPart port_polish[2];
    int port_polish_id[2];
    EngineBalancePart engine_balance[2];
    int engine_balance_id[2];
    NaTuningPart na_tuning[4];
    int na_tuning_id[4];
    DisplacementPart displacement[2];
    int displacement_id[2];
    TurboPart turbo[5];
    int turbo_id[5];
    IntercoolerPart intercooler[3];
    int intercooler_id[3];
    MufflerPart muffler[4];
    int muffler_id[4];
    WeightReductionPart weight_reduction[4];
    int weight_reduction_id[4];
    RacingModPart racing_mod[5];
    int racing_mod_id[5];
    AscPart asc[2];
    int asc_id[2];
    TcsPart tcs[2];
    int tcs_id[2];
    LsdPart lsd[6];
    int lsd_id[6];
    BodyPart body;
    int body_id;
    DimensionsPart dimensions;
    int dimensions_id;
    EnginePart engine;
    int engine_id;
    DrivetrainPart drivetrain;
    int drivetrain_id;
    CarPartGrades grades;
} CarSource;

typedef struct {
    unsigned short weight, power, torque;
    unsigned char drive;
} CarPerformanceSummary;

void compute_car_performance_summary(CarSource *car, CarPerformanceSummary *summary);
void apply_car_part_selection(CarSource *car, int setting, int grade);

#endif
