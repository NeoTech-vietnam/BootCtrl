/*<NeoTechHead>
 *************************************************************************
 *                              NeoTech
 *************************************************************************
 *
 * /   / /////  ///  ///// /////  ///  /   /
 * //  / /     /   /   /   /     /   / /   /
 * / / / ///   /   /   /   ///   /     /////
 * /  // /     /   /   /   /     /   / /   /
 * /   / /////  ///    /   /////  ///  /   /
 *
 *************************************************************************
 * Administrative Information
 *************************************************************************
 *
 * $Filename__:BootCtrl.h$
 *
 * $Author____:Nguyen Ba Vu Thach$
 *
 * $Function__:Control the configured NeoCam startup steps and stop them in reverse order.$
 *
 *************************************************************************
 * $Domain____:NeoTech$
 * $User______:Nguyen Ba Vu Thach$
 * $Date______:21.12.2026$
 * $Class_____:BootCtrl$
 * $Name______:BootCtrl$
 * $Variant___:1.0.0$
 * $Revision__:1$
 * $Type______:H$
 * $State_____:INDEVELOP$
 *
 *************************************************************************
 * List Of Changes
 *
 * $History
 *
 * 1.0.0; 1     21.12.2026 Nguyen Ba Vu Thach
 *   Initial version.
 *
 * $
 *
 *************************************************************************
</NeoTechHead>*/

#ifndef BOOTCTRL_H
#define BOOTCTRL_H

/*
 **********************************************************************************************************************
 * Includes
 **********************************************************************************************************************
 */

#include "Neo_Types.h"

/*
 **********************************************************************************************************************
 * Defines / Macros
 **********************************************************************************************************************
 */

/*
 **********************************************************************************************************************
 * Types
 **********************************************************************************************************************
 */

/** @brief   TRACE[NEOCAM-SWS-BootCtrl-001]
 *  @details One startup step, supplied by the product composition.
 *           name identifies the step: BootCtrl_StatusType.stage points to it when
 *           the step fails, so a failed boot says which step broke.
 *           start brings the step up; steps are started in table order.
 *           stop takes the step down; steps are stopped in reverse order. It is
 *           also called for a step whose own start failed, and again after it
 *           has failed itself, so it must accept an attempted start and a retry.
 *           All three members are mandatory; a NULL member is rejected by
 *           BootCtrl_Start. Both callbacks report a Neo_StatusType.
 */
typedef struct
{
    const char *name;
    Neo_StatusType (*start)(void);
    Neo_StatusType (*stop)(void);
} BootCtrl_StepType;

/** @brief   TRACE[NEOCAM-SWS-BootCtrl-001]
 *  @details Ordered step list that BootCtrl borrows from BootCtrl_Start until
 *           BootCtrl_Stop has stopped every step.
 *           steps points to the first entry; the array index is the start order.
 *           count is the number of entries. A C array passed by pointer carries
 *           no length, so the owner states it here; it must be greater than zero.
 *           The array, its names and its callbacks must stay valid and unchanged
 *           while they are borrowed.
 */
typedef struct
{
    const BootCtrl_StepType *steps;
    uint32 count;
} BootCtrl_ConfigType;

/** @brief   TRACE[NEOCAM-SWS-BootCtrl-001]
 *  @details Snapshot of lifecycle progress and errors, returned by value.
 *           primary is the original failure since the last accepted start: the
 *           failing start result, or the first failing stop result when no start
 *           failed. NEO_OK means no failure.
 *           cleanup is the first failing stop result, NEO_OK when every stop
 *           succeeded. It keeps a rollback failure apart from the start failure.
 *           stage is the name of the step that produced primary, NULL when
 *           primary is NEO_OK.
 *           active_steps is the number of steps still owned: started or
 *           attempted, and not yet stopped. Zero after a complete stop.
 */
typedef struct
{
    Neo_StatusType primary;
    Neo_StatusType cleanup;
    const char *stage;
    uint32 active_steps;
} BootCtrl_StatusType;

/*
 **********************************************************************************************************************
 * Extern declarations
 **********************************************************************************************************************
 */

#ifdef __cplusplus
extern "C"
{
#endif

/*
 **********************************************************************************************************************
 * Function prototypes
 **********************************************************************************************************************
 */

/** @brief   TRACE[NEOCAM-SWS-BootCtrl-001]
 *  @details Validate the whole step list, then start the steps in table order.
 *           Nothing is started and the status is unchanged when the call is
 *           rejected. An accepted call clears the previous status. If a start
 *           fails, the steps are stopped in reverse order beginning with the
 *           failed step, and the failing start result is returned even when that
 *           rollback fails too.
 *  @param[in] config Step list; borrowed until BootCtrl_Stop has stopped every step.
 *  @return  NEO_OK; NEO_E_PARAM for a NULL config, NULL steps, zero count or a
 *           step with a NULL name, start or stop; NEO_E_STATE while steps of an
 *           earlier start are still owned; otherwise the failing start result.
 *  @pre     Task context, never from an ISR. The composition owner serializes
 *           every lifecycle call and status read.
 */
Neo_StatusType BootCtrl_Start(const BootCtrl_ConfigType *config);

/** @brief   TRACE[NEOCAM-SWS-BootCtrl-001]
 *  @details Stop the owned steps in reverse start order. A failing stop ends the
 *           call: that step and the steps before it stay owned, so the next call
 *           retries from the failed step. Nothing happens when no step is owned.
 *  @return  NEO_OK, or the failing stop result.
 *  @pre     Task context, never from an ISR. The composition owner serializes
 *           every lifecycle call and status read.
 */
Neo_StatusType BootCtrl_Stop(void);

/** @brief   TRACE[NEOCAM-SWS-BootCtrl-001]
 *  @details Read the lifecycle status: the original failure, the step it
 *           happened in, the first cleanup failure and the number of steps
 *           still owned. The call changes no state.
 *  @return  BootCtrl_StatusType by value; see the type for each member.
 *  @pre     Read from the serialized lifecycle context, never from an ISR.
 */
BootCtrl_StatusType BootCtrl_GetStatus(void);

/** @brief   TRACE[NEOCAM-SWS-BootCtrl-002]
 *  @details Initialize the default ESP-IDF NVS partition once. A call while
 *           already initialized does nothing. A native failure is logged and
 *           the partition is never erased. Implemented in BootCtrl_EspIdf.c.
 *  @return  NEO_OK, or NEO_E_IO when the native initialization fails.
 *  @pre     Task context, never from an ISR. The composition owner serializes
 *           every lifecycle call.
 */
Neo_StatusType BootCtrl_PlatformInit(void);

/** @brief   TRACE[NEOCAM-SWS-BootCtrl-002]
 *  @details Deinitialize NVS when this adapter initialized it. A call while not
 *           initialized does nothing. A native failure is logged and leaves the
 *           adapter initialized, so the call can be repeated.
 *  @return  NEO_OK, or NEO_E_IO when the native deinitialization fails.
 *  @pre     Task context, never from an ISR. The composition owner serializes
 *           every lifecycle call.
 */
Neo_StatusType BootCtrl_PlatformDeinit(void);

#ifdef __cplusplus
}
#endif

#endif /* BOOTCTRL_H */
