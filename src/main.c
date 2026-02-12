#include <libubox/blobmsg_json.h>
#include <libserialport.h>
#include <libubus.h>
#include <syslog.h>
#include "controller.h"
#include "ubus.h"

int main(int argc, char **argv)
{
     setlogmask(LOG_UPTO(LOG_INFO));
    openlog("esp_controller", LOG_CONS | LOG_PID | LOG_NDELAY, LOG_LOCAL0);
	struct ubus_context *ctx;

	uloop_init();
    syslog(LOG_DEBUG, "try to connect to ubus\n");

	ctx = ubus_connect(NULL);
	if (!ctx) {
        syslog(LOG_ERR, "Failed to connect to ubus\n");
		return -1;
	}
    syslog(LOG_DEBUG, "connected to ubus\n");
	ubus_add_uloop(ctx);
	ubus_add_object(ctx, &esp_object);
	uloop_run();
	ubus_free(ctx);
	uloop_done();
    closelog();
	return 0;
}


