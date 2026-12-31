#ifndef CAR_PART_LOADER_H
#define CAR_PART_LOADER_H

#include "car/car_parts.h"
#include "car/packed_table.h"

unsigned int initialize_car_record_from_id(unsigned int id, CarRecord *record);
int find_car_part_row_by_kind(int kind, int id, unsigned int *price);
unsigned int find_car_table5_row_by_variant(unsigned int id, unsigned int variant, unsigned int price);
void compute_car_performance_summary(CarSource *car, CarPerformanceSummary *summary);
void apply_car_part_selection(CarSource *car, int setting, int grade);

/* CARPREP and GTMENU each link their own copy of this loader. */
static inline int read_car_part_byte(int table, int row, int field)
{
    const unsigned char *part = table_lookup_row(table, row);
    return part[field];
}

/* Populates every installed and purchasable part slot (suspension, brakes,
 * tires, drivetrain, turbo/NA, weight, aero, LSD) indexed by upgrade grade. */
static void load_car_parts_by_grade(CarSource *p, int id)
{
    CarRecord rec;
    SuspensionPart *suspension;
    BrakePart *brakes;
    BrakeControllerPart *brake_controller;
    FrontTirePart *front_tire;
    RearTirePart *rear_tire;
    TransmissionPart *transmission;
    ClutchPart *clutch;
    FlywheelPart *flywheel;
    DriveshaftPart *driveshaft;
    ComputerPart *computer;
    PortPolishPart *port_polish;
    EngineBalancePart *engine_balance;
    NaTuningPart *na_tuning;
    DisplacementPart *displacement;
    TurboPart *turbo;
    IntercoolerPart *intercooler;
    MufflerPart *muffler;
    WeightReductionPart *weight_reduction;
    RacingModPart *racing_mod;
    AscPart *asc;
    TcsPart *tcs;
    LsdPart *lsd;
    TireParams *params;
    TirePairData *pair;
    TireCurve *rear_curve;
    TireCurve *front_curve;
    int n;
    int grade;
    int i;

    initialize_car_record_from_id(id, &rec);

    n = rec.fields[7];
    suspension = table_lookup_row(CAR_TABLE_SUSPENSION, n);
    grade = suspension->grade;
    p->suspension[grade] = *suspension;
    p->suspension_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(35 + i, id, 0);
        if (n >= 0) {
            suspension = table_lookup_row(CAR_TABLE_SUSPENSION, n);
            p->suspension[i + 1] = *suspension;
            p->suspension_id[i + 1] = n;
        }
    }

    n = rec.fields[0];
    brakes = table_lookup_row(CAR_TABLE_BRAKES, n);
    grade = brakes->grade;
    p->brakes[grade] = *brakes;
    p->brakes_id[grade] = n;
    i = 0;
    while (i < 1) {
        n = find_car_part_row_by_kind(1 + i, id, 0);
        if (n >= 0) {
            brakes = table_lookup_row(CAR_TABLE_BRAKES, n);
            p->brakes[i + 1] = *brakes;
            p->brakes_id[i + 1] = n;
        }
        i++;
    }

    n = rec.fields[1];
    brake_controller = table_lookup_row(CAR_TABLE_BRAKE_CONTROLLER, n);
    grade = brake_controller->grade;
    p->brake_controller[grade] = *brake_controller;
    p->brake_controller_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(2 + i, id, 0);
        if (n >= 0) {
            brake_controller = table_lookup_row(CAR_TABLE_BRAKE_CONTROLLER, n);
            p->brake_controller[i + 1] = *brake_controller;
            p->brake_controller_id[i + 1] = n;
        }
    }

    n = rec.fields[9];
    front_tire = table_lookup_row(CAR_TABLE_FRONT_TIRE, n);
    p->front_tire[0] = *front_tire;
    p->front_tire_id[0] = n;
    p->front_tire[8] = *front_tire;
    p->front_tire_id[8] = n;
    p->front_tire[9] = *front_tire;
    p->front_tire_id[9] = n;
    params = table_lookup_row(CAR_TABLE_TIRE_PARAMS, front_tire->params);
    p->front_tire_params[0] = *params;
    p->front_tire_params[8] = *params;
    p->front_tire_params[9] = *params;
    front_curve = table_lookup_row(CAR_TABLE_TIRE_CURVE, front_tire->curve);
    p->front_tire_curve[0] = *front_curve;
    pair = table_lookup_row(CAR_TABLE_TIRE_PAIR, front_tire->pair);
    p->tire_pair[0] = *pair;
    p->tire_pair[8] = *pair;
    p->tire_pair[9] = *pair;
    for (i = 0; i < 7; i++) {
        n = find_car_part_row_by_kind(39 + i, id, 0);
        if (n >= 0) {
            front_tire = table_lookup_row(CAR_TABLE_FRONT_TIRE, n);
            p->front_tire[i + 1] = *front_tire;
            p->front_tire_id[i + 1] = n;
            p->front_tire_params[i + 1] = *(TireParams *)table_lookup_row(CAR_TABLE_TIRE_PARAMS, front_tire->params);
            front_curve = table_lookup_row(CAR_TABLE_TIRE_CURVE, front_tire->curve);
            p->front_tire_curve[i + 1] = *front_curve;
            p->tire_pair[i + 1] = *(TirePairData *)table_lookup_row(CAR_TABLE_TIRE_PAIR, front_tire->pair);
        }
    }

    n = rec.fields[10];
    rear_tire = table_lookup_row(CAR_TABLE_REAR_TIRE, n);
    p->rear_tire[0] = *rear_tire;
    p->rear_tire_id[0] = n;
    p->rear_tire[8] = *rear_tire;
    p->rear_tire_id[8] = n;
    p->rear_tire[9] = *rear_tire;
    p->rear_tire_id[9] = n;
    params = table_lookup_row(CAR_TABLE_TIRE_PARAMS, rear_tire->params);
    p->rear_tire_params[0] = *params;
    p->rear_tire_params[8] = *params;
    p->rear_tire_params[9] = *params;
    rear_curve = table_lookup_row(CAR_TABLE_TIRE_CURVE, rear_tire->curve);
    p->rear_tire_curve[0] = *rear_curve;
    p->rear_tire_curve[8] = *rear_curve;
    p->rear_tire_curve[9] = *rear_curve;
    for (i = 0; i < 7; i++) {
        n = find_car_part_row_by_kind(39 + i, id, 0);
        if (n >= 0) {
            rear_tire = table_lookup_row(CAR_TABLE_REAR_TIRE, n);
            p->rear_tire[i + 1] = *rear_tire;
            p->rear_tire_id[i + 1] = n;
            p->rear_tire_params[i + 1] = *(TireParams *)table_lookup_row(CAR_TABLE_TIRE_PARAMS, rear_tire->params);
            rear_curve = table_lookup_row(CAR_TABLE_TIRE_CURVE, rear_tire->curve);
            p->rear_tire_curve[i + 1] = *rear_curve;
        }
    }

    n = rec.fields[6];
    transmission = table_lookup_row(CAR_TABLE_TRANSMISSION, n);
    grade = transmission->grade;
    p->transmission[grade] = *transmission;
    p->transmission_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(13 + i, id, 0);
        if (n >= 0) {
            transmission = table_lookup_row(CAR_TABLE_TRANSMISSION, n);
            p->transmission[i + 1] = *transmission;
            p->transmission_id[i + 1] = n;
        }
    }

    n = rec.fields[20];
    clutch = table_lookup_row(CAR_TABLE_CLUTCH, n);
    grade = clutch->grade;
    p->clutch[grade] = *clutch;
    p->clutch_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(3 + i, id, 0);
        if (n >= 0) {
            clutch = table_lookup_row(CAR_TABLE_CLUTCH, n);
            p->clutch[i + 1] = *clutch;
            p->clutch_id[i + 1] = n;
        }
    }

    n = rec.fields[19];
    flywheel = table_lookup_row(CAR_TABLE_FLYWHEEL, n);
    grade = flywheel->grade;
    p->flywheel[grade] = *flywheel;
    p->flywheel_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(10 + i, id, 0);
        if (n >= 0) {
            flywheel = table_lookup_row(CAR_TABLE_FLYWHEEL, n);
            p->flywheel[i + 1] = *flywheel;
            p->flywheel_id[i + 1] = n;
        }
    }

    n = rec.fields[21];
    driveshaft = table_lookup_row(CAR_TABLE_DRIVESHAFT, n);
    grade = driveshaft->grade;
    p->driveshaft[grade] = *driveshaft;
    p->driveshaft_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(33 + i, id, 0);
        if (n >= 0) {
            driveshaft = table_lookup_row(CAR_TABLE_DRIVESHAFT, n);
            p->driveshaft[i + 1] = *driveshaft;
            p->driveshaft_id[i + 1] = n;
        }
    }

    n = rec.fields[16];
    computer = table_lookup_row(CAR_TABLE_COMPUTER, n);
    grade = computer->grade;
    p->computer[grade] = *computer;
    p->computer_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(6 + i, id, 0);
        if (n >= 0) {
            computer = table_lookup_row(CAR_TABLE_COMPUTER, n);
            p->computer[i + 1] = *computer;
            p->computer_id[i + 1] = n;
        }
    }

    n = rec.fields[13];
    port_polish = table_lookup_row(CAR_TABLE_PORT_POLISH, n);
    grade = port_polish->grade;
    p->port_polish[grade] = *port_polish;
    p->port_polish_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(32 + i, id, 0);
        if (n >= 0) {
            port_polish = table_lookup_row(CAR_TABLE_PORT_POLISH, n);
            p->port_polish[i + 1] = *port_polish;
            p->port_polish_id[i + 1] = n;
        }
    }

    n = rec.fields[14];
    engine_balance = table_lookup_row(CAR_TABLE_ENGINE_BALANCE, n);
    grade = engine_balance->grade;
    p->engine_balance[grade] = *engine_balance;
    p->engine_balance_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(9 + i, id, 0);
        if (n >= 0) {
            engine_balance = table_lookup_row(CAR_TABLE_ENGINE_BALANCE, n);
            p->engine_balance[i + 1] = *engine_balance;
            p->engine_balance_id[i + 1] = n;
        }
    }

    n = rec.fields[17];
    na_tuning = table_lookup_row(CAR_TABLE_NA_TUNING, n);
    grade = na_tuning->grade;
    p->na_tuning[grade] = *na_tuning;
    p->na_tuning_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(29 + i, id, 0);
        if (n >= 0) {
            na_tuning = table_lookup_row(CAR_TABLE_NA_TUNING, n);
            p->na_tuning[i + 1] = *na_tuning;
            p->na_tuning_id[i + 1] = n;
        }
    }

    n = rec.fields[15];
    displacement = table_lookup_row(CAR_TABLE_DISPLACEMENT, n);
    grade = displacement->grade;
    p->displacement[grade] = *displacement;
    p->displacement_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(7 + i, id, 0);
        if (n >= 0) {
            displacement = table_lookup_row(CAR_TABLE_DISPLACEMENT, n);
            p->displacement[i + 1] = *displacement;
            p->displacement_id[i + 1] = n;
        }
    }

    n = rec.fields[18];
    turbo = table_lookup_row(CAR_TABLE_TURBO, n);
    grade = turbo->grade;
    p->turbo[grade] = *turbo;
    p->turbo_id[grade] = n;
    for (i = 0; i < 4; i++) {
        n = find_car_part_row_by_kind(46 + i, id, 0);
        if (n >= 0) {
            turbo = table_lookup_row(CAR_TABLE_TURBO, n);
            p->turbo[i + 1] = *turbo;
            p->turbo_id[i + 1] = n;
        }
    }

    n = rec.fields[23];
    intercooler = table_lookup_row(CAR_TABLE_INTERCOOLER, n);
    grade = intercooler->grade;
    p->intercooler[grade] = *intercooler;
    p->intercooler_id[grade] = n;
    for (i = 0; i < 2; i++) {
        n = find_car_part_row_by_kind(16 + i, id, 0);
        if (n >= 0) {
            intercooler = table_lookup_row(CAR_TABLE_INTERCOOLER, n);
            p->intercooler[i + 1] = *intercooler;
            p->intercooler_id[i + 1] = n;
        }
    }

    n = rec.fields[22];
    muffler = table_lookup_row(CAR_TABLE_MUFFLER, n);
    grade = muffler->grade;
    p->muffler[grade] = *muffler;
    p->muffler_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(26 + i, id, 0);
        if (n >= 0) {
            muffler = table_lookup_row(CAR_TABLE_MUFFLER, n);
            p->muffler[i + 1] = *muffler;
            p->muffler_id[i + 1] = n;
        }
    }

    n = rec.fields[11];
    weight_reduction = table_lookup_row(CAR_TABLE_WEIGHT_REDUCTION, n);
    grade = weight_reduction->grade;
    p->weight_reduction[grade] = *weight_reduction;
    p->weight_reduction_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(18 + i, id, 0);
        if (n >= 0) {
            weight_reduction = table_lookup_row(CAR_TABLE_WEIGHT_REDUCTION, n);
            p->weight_reduction[i + 1] = *weight_reduction;
            p->weight_reduction_id[i + 1] = n;
        }
    }

    n = rec.fields[12];
    racing_mod = table_lookup_row(CAR_TABLE_RACING_MOD, n);
    grade = racing_mod->grade;
    p->racing_mod[grade] = *racing_mod;
    p->racing_mod_id[grade] = n;
    for (i = 1; ; i++) {
        int sel;

        if (i >= 5)
            break;
        n = (int)find_car_table5_row_by_variant((unsigned int)id, (unsigned char)i, (unsigned int)&sel);
        if (n >= 0) {
            racing_mod = table_lookup_row(CAR_TABLE_RACING_MOD, n);
            p->racing_mod[i] = *racing_mod;
            p->racing_mod_id[i] = n;
        }
    }

    n = rec.fields[24];
    asc = table_lookup_row(CAR_TABLE_ASC, n);
    grade = asc->grade;
    p->asc[grade] = *asc;
    p->asc_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(i, id, 0);
        if (n >= 0) {
            asc = table_lookup_row(CAR_TABLE_ASC, n);
            p->asc[i + 1] = *asc;
            p->asc_id[i + 1] = n;
        }
    }

    n = rec.fields[25];
    tcs = table_lookup_row(CAR_TABLE_TCS, n);
    grade = tcs->grade;
    p->tcs[grade] = *tcs;
    p->tcs_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(38 + i, id, 0);
        if (n >= 0) {
            tcs = table_lookup_row(CAR_TABLE_TCS, n);
            p->tcs[i + 1] = *tcs;
            p->tcs_id[i + 1] = n;
        }
    }

    n = rec.fields[8];
    lsd = table_lookup_row(CAR_TABLE_LSD, n);
    grade = lsd->grade;
    p->lsd[grade] = *lsd;
    p->lsd_id[grade] = n;
    for (i = 0; i < 5; i++) {
        n = find_car_part_row_by_kind(21 + i, id, 0);
        if (n >= 0) {
            lsd = table_lookup_row(CAR_TABLE_LSD, n);
            p->lsd[i + 1] = *lsd;
            p->lsd_id[i + 1] = n;
        }
    }

    n = rec.fields[2];
    p->body = *(BodyPart *)table_lookup_row(CAR_TABLE_BODY, n);
    p->body_id = n;
    n = rec.fields[3];
    p->dimensions = *(DimensionsPart *)table_lookup_row(CAR_TABLE_DIMENSIONS, n);
    p->dimensions_id = n;
    n = rec.fields[4];
    p->engine = *(EnginePart *)table_lookup_row(CAR_TABLE_ENGINE, n);
    p->engine_id = n;
    n = rec.fields[5];
    p->drivetrain = *(DrivetrainPart *)table_lookup_row(CAR_TABLE_DRIVETRAIN, n);
    p->drivetrain_id = n;
}

static void load_car_record_grades(CarSource *car, const CarRecord *record)
{
    car->rec = *record;
    car->grades.suspension = read_car_part_byte(CAR_TABLE_SUSPENSION, record->fields[7], 8);
    car->grades.brakes = read_car_part_byte(CAR_TABLE_BRAKES, record->fields[0], 8);
    car->grades.brake_controller = read_car_part_byte(CAR_TABLE_BRAKE_CONTROLLER, record->fields[1], 8);
    car->grades.front_tire = read_car_part_byte(CAR_TABLE_FRONT_TIRE, record->fields[9], 8);
    car->grades.rear_tire = read_car_part_byte(CAR_TABLE_REAR_TIRE, record->fields[10], 4);
    car->grades.transmission = read_car_part_byte(CAR_TABLE_TRANSMISSION, record->fields[6], 8);
    car->grades.clutch = read_car_part_byte(CAR_TABLE_CLUTCH, record->fields[20], 8);
    car->grades.flywheel = read_car_part_byte(CAR_TABLE_FLYWHEEL, record->fields[19], 8);
    car->grades.driveshaft = read_car_part_byte(CAR_TABLE_DRIVESHAFT, record->fields[21], 8);
    car->grades.computer = read_car_part_byte(CAR_TABLE_COMPUTER, record->fields[16], 8);
    car->grades.port_polish = read_car_part_byte(CAR_TABLE_PORT_POLISH, record->fields[13], 8);
    car->grades.engine_balance = read_car_part_byte(CAR_TABLE_ENGINE_BALANCE, record->fields[14], 8);
    car->grades.na_tuning = read_car_part_byte(CAR_TABLE_NA_TUNING, record->fields[17], 8);
    car->grades.displacement = read_car_part_byte(CAR_TABLE_DISPLACEMENT, record->fields[15], 8);
    car->grades.turbo = read_car_part_byte(CAR_TABLE_TURBO, record->fields[18], 8);
    car->grades.intercooler = read_car_part_byte(CAR_TABLE_INTERCOOLER, record->fields[23], 8);
    car->grades.muffler = read_car_part_byte(CAR_TABLE_MUFFLER, record->fields[22], 8);
    car->grades.weight_reduction = read_car_part_byte(CAR_TABLE_WEIGHT_REDUCTION, record->fields[11], 11);
    car->grades.racing_mod = read_car_part_byte(CAR_TABLE_RACING_MOD, record->fields[12], 14);
    car->grades.asc = read_car_part_byte(CAR_TABLE_ASC, record->fields[24], 8);
    car->grades.tcs = read_car_part_byte(CAR_TABLE_TCS, record->fields[25], 8);
    car->grades.lsd = read_car_part_byte(CAR_TABLE_LSD, record->fields[8], 8);
    car->grades.body = read_car_part_byte(CAR_TABLE_BODY, record->fields[2], 8);
    car->grades.dimensions = 0;
    car->grades.engine = 0;
    car->grades.drivetrain = read_car_part_byte(CAR_TABLE_DRIVETRAIN, record->fields[5], 4);
}

#endif
