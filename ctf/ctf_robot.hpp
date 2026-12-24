/*
 * Exercise 4 - the base of every capture-the-flag robot. Don't modify this file.
 *
 * Your team is ONE class, derived from CCtfRobot. Every robot of your team runs its own copy
 * of it: six robots, six objects, that share nothing but what they send each other by radio.
 * So no static or global variables that carry information between robots (constants are fine).
 *
 *    class CMyTeam : public CCtfRobot {
 *       void Setup() override;   // once, at the start of the match
 *       void Step() override;    // every control step (10 per second)
 *    };
 *    REGISTER_CTF_TEAM(CMyTeam)
 *
 * In Step() you read the robot's senses, decide, and act:
 *
 *  - where am I        Position() [m], Heading() [counter-clockwise from +x]
 *  - the map           Map(): the arena, the boxes, both nests (ctf_map.hpp)
 *  - what I see        Blobs(): every LED the camera sees, as a color, a distance [m] and a
 *                      bearing (relative to the robot's front, counter-clockwise positive).
 *                      Robots carry a ring of 8 LEDs in their team color (RobotColor);
 *                      flags glow in FlagColor; a stunned robot glows STUNNED_COLOR.
 *                      Walls, boxes and robots hide what is behind them.
 *  - what I hear       Messages(): one per teammate in radio range (and in line of sight),
 *                      with its distance, its bearing and the bytes it sent this step.
 *  - what I touch      Rangefinders()[i], i = 0..7, in meters (see the README for the labels)
 *  - my status         Stunned(), StunLeft(), Immune(), Carrying(), Time()
 *
 *  - drive             SetWheels(left, right) [m/s], clamped to MaxWheelSpeed()
 *                      (slower while carrying a flag, 0 while stunned)
 *  - talk              Send(bytes): at most MESSAGE_SIZE bytes, heard by teammates next step
 *  - flags             PickUp(): pick up a flag within FLAG_REACH of the robot's centre. Your own flag
 *                      on the enemy's half: PickUp() sends it back to your nest
 *                      Drop(): put down the flag the robot carries, where it stands
 *
 * The LEDs belong to the referee: you cannot change your robot's colors.
 */
#ifndef CTF_ROBOT_HPP
#define CTF_ROBOT_HPP

#include "ctf_link.hpp"
#include <argos3/core/control_interface/ci_controller.h>
#include <argos3/core/utility/logging/argos_log.h>
#include <argos3/core/utility/datatypes/color.h>
#include <argos3/plugins/robots/generic/control_interface/ci_positioning_sensor.h>
#include <argos3/plugins/robots/generic/control_interface/ci_colored_blob_omnidirectional_camera_sensor.h>
#include <argos3/plugins/robots/generic/control_interface/ci_range_and_bearing_sensor.h>
#include <argos3/plugins/robots/generic/control_interface/ci_range_and_bearing_actuator.h>
#include <argos3/plugins/robots/pi-puck/control_interface/ci_pipuck_differential_drive_actuator.h>
#include <argos3/plugins/robots/pi-puck/control_interface/ci_pipuck_rangefinders_sensor.h>
#include <dlfcn.h>
#include <array>
#include <cmath>
#include <vector>

/* The label your team is registered under is set by the build (CMakeLists.txt) */
#ifndef CTF_TEAM_LABEL
#define CTF_TEAM_LABEL "ctf_team"
#endif
#define REGISTER_CTF_TEAM(CLASSNAME) REGISTER_CONTROLLER(CLASSNAME, CTF_TEAM_LABEL)

namespace argos {

   class CCtfRobot : public CCI_Controller {

   public:

      /* One LED the camera sees */
      struct SBlob {
         CColor Color;
         Real Distance;      /* m, from the robot's centre */
         CRadians Bearing;   /* relative to the robot's front, counter-clockwise positive */
      };

      /* One message a teammate sent */
      struct SMessage {
         Real Distance;              /* m, to the sender's centre */
         CRadians Bearing;           /* of the sender, relative to the robot's front */
         std::vector<UInt8> Data;    /* MESSAGE_SIZE bytes; all 0 if it sent nothing this step */
      };

      static constexpr size_t MESSAGE_SIZE = 32;   /* bytes */
      static constexpr Real FLAG_REACH = 0.06;     /* m */
      static constexpr Real ROBOT_RADIUS = 0.0362; /* m */
      static constexpr Real LED_RING_RADIUS = 0.04;/* m: the ring LEDs, around the centre */

      static CColor RobotColor(ETeam e_team) { return e_team == BLUE ? CColor::BLUE : CColor::RED; }
      static CColor FlagColor(ETeam e_team) { return e_team == BLUE ? CColor::CYAN : CColor::MAGENTA; }
      static inline const CColor STUNNED_COLOR = CColor::WHITE;

      /* ---- write these ---- */

      virtual void Setup() {}
      virtual void Step() = 0;

      /* ---- ARGoS calls these; they call yours ---- */

      void Init(TConfigurationNode&) final {
         m_pcWheels = GetActuator<CCI_PiPuckDifferentialDriveActuator>("pipuck_differential_drive");
         m_pcRadioOut = GetActuator<CCI_RangeAndBearingActuator>("range_and_bearing");
         m_pcRadioIn = GetSensor<CCI_RangeAndBearingSensor>("range_and_bearing");
         m_pcPosition = GetSensor<CCI_PositioningSensor>("positioning");
         m_pcCamera = GetSensor<CCI_ColoredBlobOmnidirectionalCameraSensor>("colored_blob_omnidirectional_camera");
         m_pcRangefinders = GetSensor<CCI_PiPuckRangefindersSensor>("pipuck_rangefinders");
         m_pcCamera->Enable();
      }

      void ControlStep() final {
         if (m_psLink == nullptr) {
            auto fnLink = reinterpret_cast<TCtfLinkFunction>(::dlsym(RTLD_DEFAULT, "ctf_link"));
            if (fnLink != nullptr) m_psLink = fnLink(GetId().c_str());
            if (m_psLink == nullptr) THROW_ARGOSEXCEPTION("robot " << GetId() << ": no capture-the-flag referee");
            Sense();
            Setup();
         } else {
            Sense();
         }
         m_psLink->WantPickUp = m_psLink->WantDrop = 0;
         m_fLeft = m_fRight = 0;
         m_pcRadioOut->ClearData();
         Step();
         Real fMax = MaxWheelSpeed();
         if (!std::isfinite(m_fLeft) || !std::isfinite(m_fRight)) m_fLeft = m_fRight = 0;   /* a NaN would crash the match */
         m_pcWheels->SetLinearVelocity(std::clamp(m_fLeft, -fMax, fMax), std::clamp(m_fRight, -fMax, fMax));
      }

   protected:

      /* ---- who and where ---- */
      ETeam Team() const { return ETeam(m_psLink->Team); }
      ETeam Enemy() const { return Other(Team()); }
      const SCtfMap& Map() const { return *m_psLink->Map; }
      Real Time() const { return m_psLink->Time; }
      const CVector2& Position() const { return m_cPosition; }
      const CRadians& Heading() const { return m_cHeading; }

      /* ---- senses ---- */
      const std::vector<SBlob>& Blobs() const { return m_vecBlobs; }
      const std::vector<SMessage>& Messages() const { return m_vecMessages; }
      const std::array<Real, 8>& Rangefinders() const { return m_arrRange; }

      /* ---- status ---- */
      bool Stunned() const { return m_psLink->Stunned != 0; }
      Real StunLeft() const { return m_psLink->StunLeft; }
      bool Immune() const { return m_psLink->Immune != 0; }
      ECarrying Carrying() const { return ECarrying(m_psLink->Carrying); }
      Real MaxWheelSpeed() const { return m_psLink->MaxWheelSpeed; }

      /* ---- actions ---- */
      void SetWheels(Real f_left, Real f_right) { m_fLeft = f_left; m_fRight = f_right; }
      void PickUp() { m_psLink->WantPickUp = 1; }
      void Drop() { m_psLink->WantDrop = 1; }
      void Send(const std::vector<UInt8>& vec_data) {
         if (vec_data.size() > MESSAGE_SIZE)
            THROW_ARGOSEXCEPTION("robot " << GetId() << ": a message has at most " << MESSAGE_SIZE << " bytes");
         for (size_t i = 0; i < vec_data.size(); ++i) m_pcRadioOut->SetData(i, vec_data[i]);
      }

   private:

      void Sense() {
         const CCI_PositioningSensor::SReading& s = m_pcPosition->GetReading();
         m_cPosition.Set(s.Position.GetX(), s.Position.GetY());
         CRadians cY, cX;
         s.Orientation.ToEulerAngles(m_cHeading, cY, cX);
         m_vecBlobs.clear();
         for (const auto* b : m_pcCamera->GetReadings().BlobList)
            m_vecBlobs.push_back({b->Color, b->Distance / 100.0, b->Angle});
         m_vecMessages.clear();
         for (const auto& p : m_pcRadioIn->GetReadings()) {
            SMessage sMsg{p.Range / 100.0, p.HorizontalBearing, {}};
            for (size_t i = 0; i < p.Data.Size() && i < MESSAGE_SIZE; ++i) sMsg.Data.push_back(p.Data[i]);
            sMsg.Data.resize(MESSAGE_SIZE, 0);
            m_vecMessages.push_back(sMsg);
         }
         m_pcRangefinders->Visit([this](const CCI_PiPuckRangefindersSensor::SInterface& s_rf) {
            if (s_rf.Label < m_arrRange.size()) m_arrRange[s_rf.Label] = s_rf.Proximity;
         });
      }

      CCI_PiPuckDifferentialDriveActuator* m_pcWheels = nullptr;
      CCI_RangeAndBearingActuator* m_pcRadioOut = nullptr;
      CCI_RangeAndBearingSensor* m_pcRadioIn = nullptr;
      CCI_PositioningSensor* m_pcPosition = nullptr;
      CCI_ColoredBlobOmnidirectionalCameraSensor* m_pcCamera = nullptr;
      CCI_PiPuckRangefindersSensor* m_pcRangefinders = nullptr;
      SCtfLink* m_psLink = nullptr;
      CVector2 m_cPosition;
      CRadians m_cHeading;
      std::vector<SBlob> m_vecBlobs;
      std::vector<SMessage> m_vecMessages;
      std::array<Real, 8> m_arrRange{};
      Real m_fLeft = 0, m_fRight = 0;
   };
}

/* A team may use only its own robots' senses, so its code doesn't compile if it uses one of these:
   the referee's links (they reach the enemy's robots too) or the simulator. */
#pragma GCC poison ctf_link TCtfLinkFunction SCtfLink dlsym dlopen CSimulator

#endif
