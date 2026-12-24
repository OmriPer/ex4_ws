/*
 * Exercise 4 - YOUR TEAM.  Team ID: ____  Student IDs: __________, __________
 */
#include "my_team.hpp"

namespace argos {

   /* Once, at the start of the match. Map() and Team() are ready here. */
   void CMyTeam::Setup() {
   }

   /* Every control step (10 per second) */
   void CMyTeam::Step() {
      /* An example of the senses - delete it:
         every 10 s, robot 0 prints how many LEDs it sees and how many teammates it hears. */
      if (GetId().back() == '0' && static_cast<int>(Time() * 10) % 100 == 0) {
         RLOG << TeamName(Team()) << " at " << Position() << ": " << Blobs().size() << " LEDs seen, "
              << Messages().size() << " teammates heard" << std::endl;
      }
      SetWheels(0, 0);
   }

   /* Keep this line: it tells ARGoS that CMyTeam is your team */
   REGISTER_CTF_TEAM(CMyTeam)
}
