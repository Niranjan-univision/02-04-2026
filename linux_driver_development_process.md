# 🚀 Linux Device Driver Cheat Sheet (Interview Ready)

---

## 🧠 1. Driver Flow (Remember This!)

Headers → Macros → Struct → Logic → Interface → Probe → Match → Register

---

## 📦 2. Required Headers

```c
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/of.h>
```

---

## 🔧 3. Macros (From Datasheet)

```c
#define REG_CTRL 0xF4
#define REG_DATA 0xF7
```

✔ Used for register addresses, commands, bit masks

---

## 🧱 4. Driver Data Structure

```c
struct my_device_data {
    struct i2c_client *client;
    int value;
};
```

✔ Stores device info + runtime data

---

## ⚙️ 5. Core Logic Functions

```c
static int read_data(struct my_device_data *data)
{
    // i2c read
    // process data
    return value;
}
```

✔ Contains:
- I2C read/write
- Bit manipulation
- Datasheet formulas

---

## 📂 6. User Interface (sysfs)

```c
static ssize_t value_show(struct device *dev,
                          struct device_attribute *attr,
                          char *buf)
{
    return sprintf(buf, "%d\n", value);
}
DEVICE_ATTR_RO(value);
```

✔ Appears in:
```
/sys/.../value
```

---

## 🔌 7. Probe Function (Entry Point)

```c
static int my_probe(struct i2c_client *client)
{
    struct my_device_data *data;

    data = devm_kzalloc(&client->dev, sizeof(*data), GFP_KERNEL);

    data->client = client;
    i2c_set_clientdata(client, data);

    return 0;
}
```

✔ Called when device matches

---

## 🧹 8. Remove Function

```c
static void my_remove(struct i2c_client *client)
{
    // cleanup
}
```

---

## 🔗 9. Device Tree Match

```c
static const struct of_device_id my_of_match[] = {
    { .compatible = "mycompany,mydevice" },
    {}
};
MODULE_DEVICE_TABLE(of, my_of_match);
```

---

## 🧩 10. Driver Structure

```c
static struct i2c_driver my_driver = {
    .driver = {
        .name = "my_driver",
        .of_match_table = my_of_match,
    },
    .probe = my_probe,
    .remove = my_remove,
};
```

---

## ⚡ 11. Register Driver

```c
module_i2c_driver(my_driver);
```

---

## 🏁 12. Module Macros (MANDATORY)

```c
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("Device Driver");
```

---

## 🔥 Key Interview Points

- probe() is entry point
- i2c_client represents device
- of_match_table links DTS to driver
- sysfs exposes data to user
- no floating point in kernel

---

## ⚠️ Common Mistakes

- Using float/double ❌
- Ignoring return values ❌
- Wrong compatible string ❌
- Not setting client data ❌

---

## 🎯 One-Line Answer

"A Linux driver initializes hardware in probe(), communicates via bus APIs like I2C, and exposes data to user space through sysfs or device nodes."

---

## 🚀 Bonus Keywords (Say in Interview)

- i2c_smbus_read
- devm_kzalloc
- sysfs_create_group
- MODULE_LICENSE
- of_device_id

---

🔥 This is enough to explain + write a basic driver in interviews.

