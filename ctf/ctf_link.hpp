/*
 * Exercise 4 - how the referee and each robot talk. Don't modify this file.
 *
 * Every robot has one SCtfLink, owned by the referee (the loop functions).
 * The referee writes the robot's status into it just before every ControlStep();
 * the robot writes its requests (pick up / drop a flag) into it during ControlStep(),
 * and the referee acts on them right after.
 *
 * You never use this file directly: ctf_robot.hpp wraps it.
 *
 * Why a plain C function and not a C++ class: each team is built into its own library, with
 * its own copy of every class. A C function with one fixed name, found at run time, is the
 * only thing the referee's library and every team's library agree on.
 */
#ifndef CTF_LINK_HPP
#define CTF_LINK_HPP

#include "ctf_map.hpp"

namespace argos {

   enum ECarrying { CARRY_NOTHING = 0, CARRY_OUR_FLAG = 1, CARRY_THEIR_FLAG = 2 };

   struct SCtfLink {
      /* referee -> robot, written before every ControlStep() */
      int Team = BLUE;              /* ETeam */
      Real Time = 0;                /* s since the start of the match */
      int Stunned = 0;              /* 1: the robot cannot move */
      Real StunLeft = 0;            /* s until it can move again */
      int Immune = 0;               /* 1: a contact cannot stun it right now */
      int Carrying = CARRY_NOTHING; /* ECarrying */
      Real MaxWheelSpeed = 0;       /* m/s: its wheels are clamped to this */
      const SCtfMap* Map = nullptr;

      /* robot -> referee, written during ControlStep() */
      int WantPickUp = 0;           /* 1: pick up a flag within reach, if there is one */
      int WantDrop = 0;             /* 1: put the flag it carries down, here */
   };
}

/* Defined in the referee's library. Returns the link of the robot with this id,
   or nullptr if the referee does not know it. */
extern "C" argos::SCtfLink* ctf_link(const char* str_robot_id);
typedef argos::SCtfLink* (*TCtfLinkFunction)(const char*);

#endif
