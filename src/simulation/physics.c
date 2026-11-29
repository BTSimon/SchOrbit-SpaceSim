#include "../../headers/physics.h"
#include "../../headers/game_state.h"
#include "../../headers/telemetry.h"
#include "../../headers/debugmalloc.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>

/*

    Majority of physics calculations are from 
    -   https://science.nasa.gov/learn/basics-of-space-flight/
    -   https://en.wikipedia.org/wiki/Spacecraft_flight_dynamics

*/

Vector calculate_gravity(double distance_from_earth) {
    Vector g_force;

    double r = (distance_from_earth+EARTH_RADIUS);

    g_force.x = 0;
    g_force.y = -(GRAV_CONST*EARTH_MASS)/pow(r, 2);

    return g_force;
}  

Vector calculate_speed(Vector speed, Vector acceleration, double delta_t) {
    Vector newSpeed;
    newSpeed.x = speed.x + (acceleration.x * delta_t);
    newSpeed.y = speed.y + (acceleration.y * delta_t);

    return newSpeed;
}

Vector calculate_acceleration(Vector acc1, Vector acc2) {
    Vector newAcc;
    newAcc.x = acc1.x + acc2.x;
    newAcc.y = acc1.y + acc2.y;

    return newAcc;
}

Coordinates calculate_position(Coordinates pos, Vector speed, Vector acc, double delta_t) {
    Coordinates newPos;
    newPos.x = pos.x + (speed.x * delta_t) + ((acc.x/2)*(delta_t*delta_t));
    newPos.y = pos.y + (speed.y * delta_t) + ((acc.y/2)*(delta_t*delta_t));

    return newPos;
}

Vector calculate_thrust(double thrust, double mass, double percentage) {
    Vector acc;

    acc.x = 0;
    acc.y = (thrust/mass) * percentage;

    return acc;
}

double calculate_air_density(double altitude) {
    return (AIR_PRESSURE_0 * pow(EULER, (-altitude/ATM_SCALE_HEIGHT)));
}

Vector calculate_drag_acceleration(Vector velocity, Drag drag_prop, Coordinates position, double mass) {
    Vector drag;
    double rho = calculate_air_density(position.y);
    drag.x = 0;
    drag.y = ((-0.5*rho*velocity.y*fabs(velocity.y)*drag_prop.drag_coefficient*drag_prop.area)/mass);
    return drag;
}

void physics_loop(double delta_time) {
    if (delta_time <= 0.0) {
        return;
    }

    if (!gameState.paused) {
        gameState.shipParams.elapsed_time += delta_time;
    
        Vector net_acceleration;
    
        // calculate g 
        Vector current_g = calculate_gravity(gameState.shipParams.realPosition.y);
    
        //calculate thrust 
    
        Vector current_thrust = {
            .x = 0,
            .y = 0
        };
    
        Vector *acc = &gameState.shipParams.acceleration;
        Vector *speed = &gameState.shipParams.speed;
        Coordinates *pos = &gameState.shipParams.realPosition;
    
        Vector drag_acc;
    
        if (speed->y < 0) {
            drag_acc = calculate_drag_acceleration(*speed, gameState.shipParams.all_drag.drag_down, *pos, gameState.shipParams.mass);
        } else {
            drag_acc = calculate_drag_acceleration(*speed, gameState.shipParams.all_drag.drag_up, *pos, gameState.shipParams.mass);
        }
    
        if (gameState.shipParams.fuel - gameState.shipParams.propellant_flow_rate * delta_time >= 0) {
            current_thrust = calculate_thrust(gameState.shipParams.thrust, gameState.shipParams.mass, gameState.thrust_level);
            gameState.shipParams.fuel -= gameState.shipParams.propellant_flow_rate * delta_time * gameState.thrust_level;
            gameState.shipParams.mass -= gameState.shipParams.propellant_flow_rate * delta_time * gameState.thrust_level;
        }
        net_acceleration = calculate_acceleration(calculate_acceleration(current_g, current_thrust), drag_acc);
    
        *acc = net_acceleration;
        *pos = calculate_position(*pos, *speed, net_acceleration, delta_time);
        *speed = calculate_speed(*speed, net_acceleration, delta_time);
    
        if (pos->y <= 0) {
            pos->y = 0; 
            speed->y = 0;
        }

        
        double thrust_to_weight = gameState.shipParams.thrust / (gameState.shipParams.mass * current_g.y);

        DataLine current_entry;
        current_entry.timestamp = gameState.shipParams.elapsed_time;
        current_entry.acceleration = net_acceleration.y;
        current_entry.mass = gameState.shipParams.mass;
        current_entry.altitude = gameState.shipParams.realPosition.y;
        current_entry.speed = gameState.shipParams.speed.y;
        current_entry.thrust = gameState.thrust_level;
        current_entry.drag = -drag_acc.y;
        current_entry.fuel = gameState.shipParams.fuel;
        current_entry.twr = -thrust_to_weight;

        double time = gameState.shipParams.elapsed_time;
        if (200 < time && time < 400 && (int)(time*10)%2 != 0) {
            return;
        } else if (400 < time && time < 800 && (int)(time*10)%4 != 0) {
            return;
        } else if (800 < time && (int)(time*10)%8 != 0) {
            return;
        }

        static bool telemetry_failure_reported;
        if (record_telemetry(current_entry) != TELEMETRY_STATUS_OK &&
            !telemetry_failure_reported) {
            fputs(
                "physics: telemetry recording stopped after an error\n",
                stderr
            );
            telemetry_failure_reported = true;
        }
    }


}
