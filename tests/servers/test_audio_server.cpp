/**************************************************************************/
/*  test_audio_server.cpp                                                 */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_audio_server)

#include "core/os/os.h"
#include "core/os/thread.h"
#include "core/templates/safe_refcount.h"
#include "servers/audio/audio_server.h"

namespace TestAudioServer {

struct SetSendJob {
	int bus = 0;
	SafeFlag started;
	SafeFlag done;
};

static void set_send_thread(void *p_job) {
	SetSendJob *job = static_cast<SetSendJob *>(p_job);
	job->started.set();
	AudioServer::get_singleton()->set_bus_send(job->bus, SNAME("Master"));
	job->done.set();
}

TEST_CASE("[Audio][AudioServer] set_bus_send is synchronized with the mixer lock") {
	AudioServer *server = AudioServer::get_singleton();
	REQUIRE(server != nullptr);
	server->add_bus();

	SetSendJob job;
	job.bus = server->get_bus_count() - 1;
	Thread thread;

	// The mixer holds this lock while it reads bus sends.
	server->lock();
	thread.start(set_send_thread, &job);
	while (!job.started.is_set()) {
		OS::get_singleton()->delay_usec(1000);
	}
	OS::get_singleton()->delay_usec(100000);
	const bool changed_while_locked = job.done.is_set();
	server->unlock();
	thread.wait_to_finish();

	CHECK_MESSAGE(!changed_while_locked, "set_bus_send must wait for the mixer lock.");
	server->remove_bus(job.bus);
}

} // namespace TestAudioServer
