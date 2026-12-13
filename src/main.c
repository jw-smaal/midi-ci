/*
 * Copyright 2026 Jan-Willem Smaal <usenet@gispen.org>
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file main.c
 * @brief Entry point for the MIDI-CI Property Exchange Explorer application.
 *
 * System architecture overview:
 *  - Transport layer (zephyr-midi): ``midi0`` binds to Flexcomm2 LPUART2
 *    (Arduino D0/D1, 31,250 baud) while Flexcomm4 LPUART4 remains dedicated
 *    to the MCU-Link console and Zephyr Shell. The driver's internal RX
 *    thread converts incoming MIDI 1.0 bytes into ``struct midi_ump`` packets.
 *  - Protocol layer (sauloverissimo/midi2): ``midi_ci_explorer`` bridges UMP
 *    SysEx7 packets between ``midi0``, ``midi2_proc`` (fragmentation and
 *    reassembly), and ``midi2_ci_dispatch`` (typed MIDI-CI callbacks).
 *  - Control layer (Zephyr Shell): ``midi_ci_shell`` exposes synchronous CLI
 *    commands decoupled from the MIDI RX thread via ``k_mutex`` and ``k_sem``.
 *
 * After initialisation, ``main()`` returns; all ongoing work is driven by the
 * ``midi_uart`` RX thread and the Zephyr Shell thread.
 *
 * @author Jan-Willem Smaal <usenet@gispen.org>
 * @date 2026-12-13
 */

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "midi_ci_explorer.h"
#include "midi_ci_shell.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/**
 * @brief Statically allocated explorer instance.
 *
 * Holds the bounded SysEx7, Property Exchange, and notification buffers in
 * BSS rather than on the ``main`` thread stack.
 */
static struct midi_ci_explorer explorer;

int main(void)
{
	const struct device *midi_dev = DEVICE_DT_GET(DT_NODELABEL(midi0));
	int ret;

	if (!device_is_ready(midi_dev)) {
		LOG_ERR("MIDI device %s is not ready", midi_dev->name);
		return -ENODEV;
	}

	ret = midi_ci_explorer_init(&explorer, midi_dev);
	if (ret != 0) {
		LOG_ERR("midi_ci_explorer_init failed: %d", ret);
		return ret;
	}

	ret = midi_ci_shell_bind(&explorer);
	if (ret != 0) {
		LOG_ERR("midi_ci_shell_bind failed: %d", ret);
		return ret;
	}

	LOG_INF("MIDI-CI Property Exchange Explorer ready on %s (MUID 0x%07X)",
		midi_dev->name, midi_ci_explorer_get_local_muid(&explorer));
	LOG_INF("Use 'midi_ci discover', 'midi_ci pe_cap', 'midi_ci get', "
		"'midi_ci set', or 'midi_ci status'");

	return 0;
}
