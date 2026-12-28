// SPDX-License-Identifier: GPL-2.0-only
/* What cedarphy expects from its platform, on Linux with one CPU. */
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/printk.h>
#include <linux/spinlock.h>

u32 phy_enter_critical(void);
void phy_exit_critical(u32 flags);
int phy_printf(const char *fmt, ...);
int rtc_get_xtal(void);
u32 esp_dport_access_reg_read(u32 addr);
void set_xpd_sar(bool on);
void coex_bt_high_prio(void);
u8 temprature_sens_read(void);
float __divsf3(float a, float b);
double __divdf3(double, double);

static DEFINE_RAW_SPINLOCK(phy_lock);

u32 phy_enter_critical(void)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&phy_lock, flags);
	return flags;
}

void phy_exit_critical(u32 flags)
{
	unsigned long irq_flags = flags;

	raw_spin_unlock_irqrestore(&phy_lock, irq_flags);
}

int phy_printf(const char *fmt, ...)
{
	va_list args;
	int r;

	va_start(args, fmt);
	r = vprintk(fmt, args);
	va_end(args);
	return r;
}

/* The boards this port supports have a 40 MHz crystal. */
int rtc_get_xtal(void) { return 40; }

/* The special DPORT read sequence is only needed with both CPUs running. */
u32 esp_dport_access_reg_read(u32 addr) { return readl((void __iomem *)addr); }

static void field(u32 addr, u32 clear, u32 set)
{
	void __iomem *reg = (void __iomem *)addr;

	writel((readl(reg) & ~clear) | set, reg);
}

/* SENS_SAR_MEAS_WAIT2 bits 19:18. 3 keeps the SAR ADC powered, 0 leaves it to the hardware. */
void set_xpd_sar(bool on)
{
	field(0x3ff4880c, 3 << 18, on ? 3 << 18 : 0);
}

/* The next two follow the register descriptions in cedarphy's TODO_LIBRTC.md, section 5. */
void coex_bt_high_prio(void)
{
	field(0x3ff5c080, 0xc0, 0);
	field(0x600310d0, 0xf0, 0);
	field(0x60031300, 0xf0, 0);
	field(0x60033d30, 0, 1);
	field(0x60033d30, 0x0f000000, 0x01000000);
	field(0x60033d30, 0x00f00000, 0x00400000);
	field(0x60033d38, 0xffff0000, 0x0c800000);
	field(0x60033d38, 0x0000ffff, 0x0000000a);
	field(0x60033d40, 0x38, 0x10);
	field(0x600041c4, 0, 0x40);
	field(0x600310d0, 0, 1);
	field(0x60031300, 0, 1);
	field(0x3ff5d040, 0x80000000, 0);
}

u8 temprature_sens_read(void)
{
	const u32 ctrl = 0x3ff4884c;
	u32 v;

	field(ctrl, 0x00ff0000, 0x00020000);
	field(ctrl, 0, 0x02000000);
	field(ctrl, 0x01000000, 0);
	field(ctrl, 0, 0x01000000);
	udelay(100);
	field(ctrl, 0, 0x04000000);
	udelay(2);
	v = readl((void __iomem *)0x3ff48844);
	field(ctrl, 0x04000000, 0);
	field(ctrl, 0x01000000, 0);
	field(ctrl, 0x02000000, 0);
	return v >> 22;
}

/* Call the ROM directly. GCC can narrow a double division back to __divsf3. */
float __divsf3(float a, float b)
{
	return __divdf3(a, b);
}
