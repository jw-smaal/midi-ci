MIDI-CI Property Exchange Explorer
##################################

Overview
********

This Zephyr RTOS application tests Universal MIDI Packet (UMP) SysEx7
transmission and reception over 5-pin DIN MIDI 1.0 on UART, and serves as a
showcase for integrating higher-layer MIDI-CI Property Exchange functions on
top of a serial MIDI 1.0 driver.

The application provides an interactive Zephyr Shell (``midi_ci``) for
MIDI-CI Discovery, Property Exchange Capabilities, Get, Set, and
Subscribe/Unsubscribe transactions over a 31,250 baud UART link.

Modules Used
************

This application combines two Zephyr West modules (listed in ``west.yml``):

* **zephyr-midi** (``https://github.com/jw-smaal/zephyr-midi``):
  Provides the ``midi_uart`` device driver (``<zephyr/drivers/midi.h>``) and
  the ``midi1_ump`` library for translating between MIDI 1.0 serial byte
  streams and UMP packets, including 64-bit ``UMP_MT_DATA_64`` (SysEx7)
  framing and interleaved System Real-Time handling.
* **midi2** by **Saulo Verissimo**
  (``https://github.com/sauloverissimo/midi2``, MIT licence):
  Performs the MIDI 2.0 and MIDI-CI protocol handling, providing
  ``midi2_proc`` for UMP SysEx7 fragmentation and reassembly,
  ``midi2_ci_msg`` for MIDI-CI message encoding and parsing, and
  ``midi2_ci_dispatch`` for typed MIDI-CI callback dispatch.

Data Flow
*********

.. code-block:: text

   TX: midi_ci shell -> midi2_ci_build_*() -> midi2_proc_send_sysex7()
       -> midi_send() [zephyr-midi] -> UART (31250 baud, DIN5 MIDI OUT)

   RX: UART (31250 baud, DIN5 MIDI IN) -> midi_uart ISR & RX thread
       -> midi2_proc_feed() -> midi2_ci_dispatch_feed()
       -> k_sem / log output to Zephyr Shell

Hardware Setup
**************

* **Board**: NXP FRDM-MCXN947 (``frdm_mcxn947/mcxn947/cpu0``)
* **MIDI UART**: ``flexcomm2_lpuart2`` on Arduino header D0 (RX) and D1 (TX)
  at 31,250 baud, configured in
  ``boards/frdm_mcxn947_mcxn947_cpu0.overlay`` as ``midi0``.
* **Shell / Console**: ``flexcomm4_lpuart4`` on the on-board MCU-Link USB
  virtual COM port (115,200 8N1).
* **5-Pin DIN Interface**: Requires an opto-isolated MIDI IN circuit and a
  3.3 V-compatible buffered MIDI OUT stage. Do not connect 5 V-only Arduino
  MIDI shields directly to 3.3 V MCX I/O pins.

Building and Flashing
*********************

With ``zephyr-midi`` and ``midi2`` present in your West manifest:

.. code-block:: console

   west build -p always -b frdm_mcxn947/mcxn947/cpu0
   west flash

Shell Commands
**************

Open the MCU-Link serial console at 115,200 8N1 and run ``midi_ci`` commands:

.. code-block:: text

   midi_ci discover [v1|v2]
   midi_ci pe_cap
   midi_ci get <resource> [extra_json]
   midi_ci set <resource> <json_body>
   midi_ci subscribe <resource> [extra_json]
   midi_ci unsubscribe <resource> <subscribe_id>
   midi_ci debug <on|off>
   midi_ci status

Example session against a Korg modwave (firmware 2.1.8, MIDI-CI v1.1,
128-byte SysEx chunk limit, with interleaved ``0xF8`` Timing Clock):

.. code-block:: text

   midi_ci discover
   midi_ci pe_cap
   midi_ci get ResourceList
   midi_ci get DeviceInfo
   midi_ci get ChannelList
   midi_ci get ProgramList '{"offset":0,"limit":8}'
   midi_ci get X-ParameterList
   midi_ci get X-ProgramEdit
   midi_ci subscribe ChannelList

Verified Output (KORG modwave)
******************************

Captured over 5-pin DIN MIDI 1.0 between an NXP FRDM-MCXN947 and a KORG
modwave (firmware 2.1.8, MIDI-CI v1.1, 128-byte SysEx chunks, with live
``0xF8`` Timing Clock interleaved on the wire):

.. code-block:: text

   uart:~$ midi_ci discover
   Broadcasting MIDI-CI v1.2 Discovery (local MUID 0xAE00E57)...
   Discovered MIDI-CI peer:
     Peer MUID:      0xA9FB4BB
     Manufacturer:   42 00 00
     Family ID:      0x00E5
     Model ID:       0x0001
     SW Revision:    12.00.02.00
     CI Version:     0x01
     CI Categories:  0x08 (Profile=0 PE=1 PI=0)
     Max SysEx Size: 128 bytes

   uart:~$ midi_ci pe_cap
   Property Exchange Capabilities:
     numSimultaneousRequests: 1
     PE Version:              0.0

   uart:~$ midi_ci get DeviceInfo
   PE Get 'DeviceInfo' (2/2 chunks, 168 bytes):
   Header: {"status":200}
   {
     "manufacturerId": [
       66,
       0,
       0
     ],
     "manufacturer": "KORG Inc.",
     "familyId": [
       101,
       1
     ],
     "family": "modwave",
     "modelId": [
       1,
       0
     ],
     "model": "original",
     "versionId": [
       18,
       0,
       2,
       0
     ],
     "version": "2.1.8"
   }

   uart:~$ midi_ci get ChannelList
   PE Get 'ChannelList' (3/3 chunks, 206 bytes):
   Header: {"status":200}
   [
     {
       "title": "modwave",
       "channel": 13,
       "programTitle": "Wavetabe Arr",
       "links": [
         {
           "resource": "ProgramList",
           "resId": "setlist",
           "title": "2022Mei_POPRADAR"
         },
         {
           "resource": "X-ParameterList"
         },
         {
           "resource": "X-ProgramEdit"
         }
       ]
     }
   ]

Live subscription notifications after subscribing to ``ChannelList`` and
``X-ProgramEdit`` (patch changes emit ``"command":"notify"`` invalidations;
Mod Knob turns emit ``"command":"partial"`` JSON Pointer updates):

.. code-block:: text

   [00:02:42.637,000] <inf> midi_ci_explorer: PE Notify (chunks=1, 0B) hdr={"command":"notify","subscribeId":"chlst"}
   [00:02:42.659,000] <inf> midi_ci_explorer: PE Notify (chunks=1, 0B) hdr={"command":"notify","subscribeId":"param"}
   [00:04:46.398,000] <inf> midi_ci_explorer: PE Notify body: {"/currentValues/0/displayValue":"+27.0"}
   [00:04:46.429,000] <inf> midi_ci_explorer: PE Notify (chunks=1, 29B) hdr={"command":"partial","subscribeId":"param"}
   [00:04:46.429,000] <inf> midi_ci_explorer: PE Notify body: {"/currentValues/0/value":81}

Loopback Testing
****************

Connecting MIDI OUT directly to MIDI IN allows local verification without an
external synthesiser. Running ``midi_ci discover`` in loopback causes the
board to receive its own Discovery Request (``0x70``), transmit a Discovery
Reply (``0x71``), and complete discovery against its own MUID.

Author and Credits
******************

* **Application and zephyr-midi driver**: Jan-Willem Smaal <usenet@gispen.org>
* **midi2 library**: Saulo Verissimo (``https://github.com/sauloverissimo/midi2``),
  which implements the UMP SysEx7 processing, MIDI-CI message framing, and
  typed MIDI-CI dispatch used by this application.

Licence
*******

This application is licensed under the Apache License 2.0 (see ``LICENSE``).
External modules fetched via ``west.yml`` retain their own licences:

* **midi2** (Saulo Verissimo): MIT Licence.
* **Zephyr RTOS**: Apache License 2.0 (and third-party component licences
  as documented in the Zephyr tree).
* **zephyr-midi**: Apache License 2.0.
