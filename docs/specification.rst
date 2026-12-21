.. _sws-bootctrl:

Specification of BootCtrl
=========================

.. list-table:: Document metadata
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Document ID
     - ``NEOCAM-SWS-BootCtrl``
   * - Owner
     - NeoCam integration
   * - Status
     - Reference for the selected NeoCam release
   * - Selected ref
     - ``bootctrl/1.0.0@neotech/prototype``
   * - Source commit
     - `e5f17adbe77c41d6d17f8635706679d39162a507 <https://github.com/NeoTech-vietnam/BootCtrl/tree/e5f17adbe77c41d6d17f8635706679d39162a507>`__

.. list-table:: Document change history
   :header-rows: 1

   * - Date
     - Revision
     - Description
   * - 2026-11-22
     - 1.0
     - Initial specification of the manifest-selected implementation.
   * - 2026-12-21
     - 1.1
     - Describe type members, service behavior, calling context and requirement links to the same level as the ``BootCtrl.h`` interface comments. No change of behavior.

.. contents:: Contents
   :local:
   :depth: 2
   :class: this-will-duplicate-information-and-it-is-still-useful-here

1 Introduction and functional overview
--------------------------------------

BootCtrl runs the configured NeoCam startup steps and stops them in reverse order. Its ESP-IDF adapter owns the product's NVS initialization stage.

2 Acronyms and abbreviations
----------------------------

.. list-table:: Terminology
   :header-rows: 1

   * - Term
     - Meaning
   * - NVS
     - ESP-IDF non-volatile storage service.
   * - Rollback
     - Reverse cleanup of started or attempted stages after a failure.

3 Related documentation
-----------------------

* `NeoCam architecture and adaptation profile <https://neotech-vietnam.github.io/neocam_csw/architecture/architecture.html>`__
* `NeoCam runtime reference <https://neotech-vietnam.github.io/neocam_csw/operations/runtime.html>`__
* `NeoCam validation <https://neotech-vietnam.github.io/neocam_csw/validation/validation.html>`__

4 Constraints and assumptions
-----------------------------

* The composition owner serializes lifecycle operations and status reads. Use task context, never an ISR.
* The configuration array, its step names and its callbacks must remain valid and unchanged until cleanup completes. Each stop callback must handle an attempted start and allow retry.

5 Dependencies and file structure
---------------------------------

.. list-table:: Dependencies
   :header-rows: 1

   * - Dependency
     - Purpose
   * - `NeoContracts <https://neotech-vietnam.github.io/NeoContracts/specification.html>`__
     - Defines shared return codes.
   * - ESP-IDF NVS and logging
     - Initialize and deinitialize the default NVS partition and record native errors.
   * - ``Conf/__CONFIG/NeoCam_Composition.c``
     - Supplies the static step list and callbacks.

**Source files**

`BootCtrl.h <https://github.com/NeoTech-vietnam/BootCtrl/blob/e5f17adbe77c41d6d17f8635706679d39162a507/BootCtrl.h>`__, `BootCtrl.c <https://github.com/NeoTech-vietnam/BootCtrl/blob/e5f17adbe77c41d6d17f8635706679d39162a507/BootCtrl.c>`__, `BootCtrl_EspIdf.c <https://github.com/NeoTech-vietnam/BootCtrl/blob/e5f17adbe77c41d6d17f8635706679d39162a507/BootCtrl_EspIdf.c>`__, `module.cmake <https://github.com/NeoTech-vietnam/BootCtrl/blob/e5f17adbe77c41d6d17f8635706679d39162a507/module.cmake>`__.

6 Requirements traceability
---------------------------

.. list-table:: Requirements traceability
   :header-rows: 1

   * - Requirement
     - Description
     - Satisfied by
     - Verification evidence
   * - ``NEOCAM-SWS-BootCtrl-001``
     - Start steps in order and retain ownership when cleanup fails.
     - :ref:`Startup and reverse cleanup <sws-bootctrl-order>`
     - `test/test_boot_ctrl.c <https://github.com/NeoTech-vietnam/BootCtrl/blob/e5f17adbe77c41d6d17f8635706679d39162a507/test/test_boot_ctrl.c>`__
   * - ``NEOCAM-SWS-BootCtrl-002``
     - Initialize NVS and preserve storage on errors.
     - :ref:`NVS lifecycle <sws-bootctrl-nvs>`
     - `test/test_nvs.c <https://github.com/NeoTech-vietnam/BootCtrl/blob/e5f17adbe77c41d6d17f8635706679d39162a507/test/test_nvs.c>`__

7 Functional specification
--------------------------

.. _sws-bootctrl-order:

Startup and reverse cleanup
~~~~~~~~~~~~~~~~~~~~~~~~~~~

BootCtrl validates the whole step list before starting. A rejected call starts nothing and leaves the status unchanged. An accepted call clears the previous status and starts the steps in table order. If a start fails, rollback runs in reverse order and includes the failed step. A failed stop ends the stop sequence and leaves that step and earlier dependencies active for retry, so the next stop begins at the failed step. Stopping when no step is owned does nothing. Status preserves the original failure, failed stage and first cleanup failure.

.. _sws-bootctrl-nvs:

NVS lifecycle
~~~~~~~~~~~~~

An initialized adapter skips redundant initialization, and an adapter that is not initialized skips deinitialization. Failed native initialization or deinitialization is logged and maps to an I/O error. A failed deinitialization leaves the adapter initialized, so it can be repeated. The adapter never erases the partition.

Error classification
~~~~~~~~~~~~~~~~~~~~

Invalid configuration returns ``NEO_E_PARAM``: a null configuration, a null step array, a zero count, or a step with a null name, start or stop callback. Starting while stages remain owned returns ``NEO_E_STATE``. Start returns the failing start result even if rollback also fails. Stop returns the failing stop result.

8 API specification
-------------------

Types
~~~~~

.. list-table:: BootCtrl_StepType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``BootCtrl_StepType``
   * - Requirement
     - ``NEOCAM-SWS-BootCtrl-001``
   * - Kind
     - Structure
   * - Representation / range
     - Stage name and start/stop function pointers. All three members are mandatory.
   * - Description
     - One startup step, supplied by the product composition. Each callback returns a ``Neo_StatusType``.
   * - Available via
     - ``BootCtrl.h``

.. list-table:: BootCtrl_StepType members
   :header-rows: 1

   * - Member
     - Type
     - Description
   * - ``name``
     - ``const char *``
     - Identifies the step. ``BootCtrl_StatusType.stage`` points to it when the step fails, so a failed boot says which step broke. A null name is rejected by ``BootCtrl_Start``.
   * - ``start``
     - ``Neo_StatusType (*)(void)``
     - Brings the step up. Steps are started in table order. A null callback is rejected by ``BootCtrl_Start``.
   * - ``stop``
     - ``Neo_StatusType (*)(void)``
     - Takes the step down. Steps are stopped in reverse order. It is also called for a step whose own start failed, and again after it has failed itself, so it must accept an attempted start and a retry. A null callback is rejected by ``BootCtrl_Start``.

.. list-table:: BootCtrl_ConfigType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``BootCtrl_ConfigType``
   * - Requirement
     - ``NEOCAM-SWS-BootCtrl-001``
   * - Kind
     - Structure
   * - Representation / range
     - Pointer to a step array and ``uint32`` count greater than zero.
   * - Description
     - Ordered step list that BootCtrl borrows from ``BootCtrl_Start`` until ``BootCtrl_Stop`` has stopped every step. The array, its names and its callbacks must stay valid and unchanged while they are borrowed.
   * - Available via
     - ``BootCtrl.h``

.. list-table:: BootCtrl_ConfigType members
   :header-rows: 1

   * - Member
     - Type
     - Description
   * - ``steps``
     - ``const BootCtrl_StepType *``
     - Points to the first entry. The array index is the start order. Must not be null.
   * - ``count``
     - ``uint32``
     - Number of entries. A C array passed by pointer carries no length, so the owner states it here. Must be greater than zero.

.. list-table:: BootCtrl_StatusType
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Name
     - ``BootCtrl_StatusType``
   * - Requirement
     - ``NEOCAM-SWS-BootCtrl-001``
   * - Kind
     - Structure
   * - Representation / range
     - Primary and cleanup results, stage name and active count.
   * - Description
     - Snapshot of lifecycle progress and errors, returned by value.
   * - Available via
     - ``BootCtrl.h``

.. list-table:: BootCtrl_StatusType members
   :header-rows: 1

   * - Member
     - Type
     - Description
   * - ``primary``
     - ``Neo_StatusType``
     - The original failure since the last accepted start: the failing start result, or the first failing stop result when no start failed. ``NEO_OK`` means no failure.
   * - ``cleanup``
     - ``Neo_StatusType``
     - The first failing stop result, ``NEO_OK`` when every stop succeeded. It keeps a rollback failure apart from the start failure.
   * - ``stage``
     - ``const char *``
     - Name of the step that produced ``primary``, null when ``primary`` is ``NEO_OK``.
   * - ``active_steps``
     - ``uint32``
     - Number of steps still owned: started or attempted, and not yet stopped. Zero after a complete stop.

Services
~~~~~~~~

.. list-table:: BootCtrl_Start
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``BootCtrl_Start``
   * - Syntax
     - ``Neo_StatusType BootCtrl_Start(const BootCtrl_ConfigType *config)``
   * - Requirement
     - ``NEOCAM-SWS-BootCtrl-001``
   * - Execution and reentrancy
     - Synchronous. Task context, never from an ISR. The composition owner serializes every lifecycle call and status read.
   * - Parameters (in)
     - ``config`` step list; borrowed until ``BootCtrl_Stop`` has stopped every step.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``; ``NEO_E_PARAM`` for a null ``config``, null ``steps``, zero ``count`` or a step with a null ``name``, ``start`` or ``stop``; ``NEO_E_STATE`` while steps of an earlier start are still owned; otherwise the failing start result.
   * - Description
     - Validates the whole step list, then starts the steps in table order. Nothing is started and the status is unchanged when the call is rejected. An accepted call clears the previous status. If a start fails, the steps are stopped in reverse order beginning with the failed step, and the failing start result is returned even when that rollback fails too.
   * - Available via
     - ``BootCtrl.h``

.. list-table:: BootCtrl_Stop
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``BootCtrl_Stop``
   * - Syntax
     - ``Neo_StatusType BootCtrl_Stop(void)``
   * - Requirement
     - ``NEOCAM-SWS-BootCtrl-001``
   * - Execution and reentrancy
     - Synchronous. Task context, never from an ISR. The composition owner serializes every lifecycle call and status read.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, or the failing stop result.
   * - Description
     - Stops the owned steps in reverse start order. A failing stop ends the call: that step and the steps before it stay owned, so the next call retries from the failed step. Nothing happens when no step is owned.
   * - Available via
     - ``BootCtrl.h``

.. list-table:: BootCtrl_GetStatus
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``BootCtrl_GetStatus``
   * - Syntax
     - ``BootCtrl_StatusType BootCtrl_GetStatus(void)``
   * - Requirement
     - ``NEOCAM-SWS-BootCtrl-001``
   * - Execution and reentrancy
     - Synchronous. Read from the serialized lifecycle context, never from an ISR.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``BootCtrl_StatusType`` by value; see the type for each member.
   * - Description
     - Reads the lifecycle status: the original failure, the step it happened in, the first cleanup failure and the number of steps still owned. The call changes no state.
   * - Available via
     - ``BootCtrl.h``

.. list-table:: BootCtrl_PlatformInit
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``BootCtrl_PlatformInit``
   * - Syntax
     - ``Neo_StatusType BootCtrl_PlatformInit(void)``
   * - Requirement
     - ``NEOCAM-SWS-BootCtrl-002``
   * - Execution and reentrancy
     - Synchronous. Task context, never from an ISR. The composition owner serializes every lifecycle call.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, or ``NEO_E_IO`` when the native initialization fails.
   * - Description
     - Initializes the default ESP-IDF NVS partition once. A call while already initialized does nothing. A native failure is logged and the partition is never erased. Implemented in ``BootCtrl_EspIdf.c``.
   * - Available via
     - ``BootCtrl.h``

.. list-table:: BootCtrl_PlatformDeinit
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Service name
     - ``BootCtrl_PlatformDeinit``
   * - Syntax
     - ``Neo_StatusType BootCtrl_PlatformDeinit(void)``
   * - Requirement
     - ``NEOCAM-SWS-BootCtrl-002``
   * - Execution and reentrancy
     - Synchronous. Task context, never from an ISR. The composition owner serializes every lifecycle call.
   * - Parameters (in)
     - None.
   * - Parameters (inout)
     - None.
   * - Parameters (out)
     - None.
   * - Return value
     - ``NEO_OK``, or ``NEO_E_IO`` when the native deinitialization fails.
   * - Description
     - Deinitializes NVS when this adapter initialized it. A call while not initialized does nothing. A native failure is logged and leaves the adapter initialized, so the call can be repeated.
   * - Available via
     - ``BootCtrl.h``

9 Sequence diagrams
-------------------

`Product startup and rollback sequence <https://neotech-vietnam.github.io/neocam_csw/architecture/architecture.html#neocam-startup-sequence>`__ shows the configured path. Each step returns to BootCtrl before the next begins.

10 Configuration specification
------------------------------

.. list-table:: Startup step list
   :header-rows: 1
   :class: specification-fields

   * - Field
     - Value
   * - Owner
     - ``Conf/__CONFIG/NeoCam_Composition.c``
   * - Type
     - ``BootCtrl_StepType`` array
   * - Default
     - NVS, JPEG pool, camera, RTE, application, Wi-Fi init, Wi-Fi start, producer, HTTP.
   * - Units or allowed values
     - Ordered named callbacks. Every entry provides a start and stop function.
   * - Effective
     - Compiled into the firmware and applied when the service starts.
