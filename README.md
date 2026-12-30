# S_SQL
# - Indonesia

## 📖 S_SQL

`S_SQL` adalah sebuah library berbasis Pawn yang dirancang untuk membantu developer **SA:MP** dalam membangun dan menjalankan query **SQL** dengan lebih mudah, terstruktur, dan juga efisien.

Library ini menyediakan beberapa fungsi untuk mengelola query **SQL** tanpa harus selalu menuliskan query **SQL** secara manual.

`S_SQL` dibuat untuk developer yang ingin memiliki struktur database code yang lebih rapi tanpa harus mengorbankan fleksibilitas SQL.

## 📦 Catatan sebelum menggunakan

Sebelum menggunakan `S_SQL`, pastikan anda sudah memiliki:

| Dependency |
|---|
| SA:MP/OpenMP Server |
| Pawn Compiler |
| MySQL Plugins |
| PawnPlus |
| YSI-Includes |

**Dependencies:**

- [SA-MP Standard Library](https://github.com/pawn-lang/samp-stdlib)
- [Pawn Standard Library](https://github.com/pawn-lang/pawn-stdlib)
- [SA-MP MySQL Plugin](https://github.com/pBlueG/SA-MP-MySQL)
- [PawnPlus](https://github.com/IllidanS4/PawnPlus)
- [YSI-Includes](https://github.com/pawn-lang/YSI-Includes)

## 🛠️ Contoh penggunaan

Berikut adalah contoh penggunaan `S_SQL`.

### 1. Mengambil data (SQL_Select)

```c
CMD:getaccount(playerid,params[])
{
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid,name,sizeof name);
    SQL_Select("account","name","character_name",name,.limit=1);
    new row = cache_num_rows();
    if(row < 1) SendClientMessage(playerid,0xFFFFFFFF,"ERROR: Unable to find your account");
    new account[MAX_PLAYER_NAME];
    cache_get_value_index(0,0,account,sizeof account);
    new string[144];
    format(string,sizeof string,"ACCOUNT: Your account name is: %s",account);
    SendClientMessage(playerid,0xFFFFFFFF,string);
    return 1;
}
```

### 2. Memperbarui data (SQL_Update)

```c
CMD:setaccountname(playerid,params[])
{
    new oldAccount[MAX_PLAYER_NAME],newAccount[MAX_PLAYER_NAME];
    if(sscanf(params,"s[24]s[24]",oldAccount,newAccount)) return SendClientMessage(playerid,0xFFFFFFFF,"USAGE: /setaccountname [Old Name] [New Name]");
    SQL_Update("account","name",newAccount,"name",oldAccount,.limit=1);
    new row = cache_affected_rows();
    if(row < 1) return SendClientMessage(playerid,0xFFFFFFFF,"ERROR: Unable to change the account name");
    new string[144];
    format(string,sizeof string,"ACCOUNT: Successfully changing account with name '%s' to '%s'",oldAccount,newAccount);
    SendClientMessage(playerid,0xFFFFFFFF,string);
    return 1;
}
```
---
## ⚙️ Cara memasang

Ada dua cara untuk memasang `S_SQL`.

### 1. Instalasi manual

**Step 1.** Download repository, bisa dengan menggunakan command di bawah ini.

```bash
git clone https://github.com/syahbiCH/S_SQL.git
```

**Step 2.** Buka folder tempat anda mendownload file tersebut, salin file:

```text
S_SQL.inc
```

**Step 3.** Pindahkan file tersebut ke folder library server anda.

- SA:MP

```text
pawno/
├── include/
│   ├── a_samp.inc
│   ├── a_mysql.inc
│   ├── PawnPlus.inc
└── └── S_SQL.inc
```

- OpenMP

```text
pawno/
├── include/
│   ├── a_samp.inc
│   ├── a_mysql.inc
│   ├── PawnPlus.inc
└── └── S_SQL.inc
```

### 2. Menggunakan sampctl

Jalankan command di bawah ini untuk memasang library dengan **sampctl**.

```bash
sampctl package ensure
```

## 🔧 Konfigurasi

Sebelum menggunakan `S_SQL`, pastikan anda melakukan hal ini.

### 1. Mendefinisikan SQL connection(Optional)

Jika anda memanggil library `S_SQL` sebelum variable koneksi handler, maka hal ini wajib dilakukan. Deklarasikan terlebih dahulu **SQL_CONNECTION** dengan variable handler anda, contoh: 

```c
new MySQL:g_SQL;
#define SQL_CONNECTION g_SQL
```

Baru setelah itu anda bisa memanggil library `S_SQL`

```c
#include <S_SQL>
```

### 2. Pastikan urutan Library benar.

Disarankan urutan Library seperti yang ada di bawah ini.
```c
#include <a_samp>
#include <PawnPlus>
#include <a_mysql>
new MySQL:g_SQL;
#define SQL_CONNECTION g_SQL
#include <S_SQL>
```

**Penting:**

- `PawnPlus` wajib di-include sebelum S_SQL.
- `a_mysql` wajib di-include sebelum S_SQL.
- Variabel koneksi yang digunakan pada `SQL_CONNECTION` harus sudah dideklarasikan sebelum `S_SQL` di-include.
- `S_SQL` sebaiknya di-include sebelum `YSI`.

Jika anda menggunakan YSI sebelum S_SQL, definisikan terlebih dahulu `YSI_NO_HEAP_MALLOC`. Contoh: 

```c
#define YSI_NO_HEAP_MALLOC
#include <a_samp>
#include <PawnPlus>
#include <a_mysql>
new MySQL:g_SQL;
#define SQL_CONNECTION g_SQL
#include <S_SQL>
```

### 3. Menghubungkan Database

Setelah konfigurasi selesai, hubungkan server ke database menggunakan fungsi dari SA-MP MySQL Plugin.

Contoh:

```c
public OnGameModeInit()
{
    g_SQL = mysql_connect("HOSTNAME","USERNAME","PASSWORD","DATABASE");
    return 1;
}
```

Pastikan koneksi database berhasil sebelum menjalankan fungsi `S_SQL`.

---

## 🚀 Fungsi bawaan

`S_SQL` menyediakan beberapa bawaan utama untuk menjalankan query database, yaitu: 
|No|Function|
|---|---|
|1|SQL_Insert|
|2|SQL_Update|
|3|SQL_Select|

### 1. SQL_Insert

Digunakan untuk memasukkan data baru ke dalam tabel.

**Syntax:**

```c
SQL_Insert(const table[],const datas[],const values[]);
```

**Contoh penggunaan:**

```c
SQL_Insert("players","name,money,level","David,5000,1");
```

Query:

```sql
INSERT INTO `players`(`name`,`money`,`level`) VALUES ('David','5000','1');
```

### 2. SQL_Update

Digunakan untuk memperbarui data yang sudah tersedia di dalam tabel database.

**Syntax:**

```c
SQL_Update(const table[],const data_update[],const data_values[],const condition[] = "",const condition_value[] = "",E_SQL_CONDITION:condition_type = S_SQL_CONDITION_AND,limit = S_SQL_UNDEFINED_INT,const condition_operator[] = "=");
```

**Contoh sederhana:**

```c
SQL_Update("players","money,level","10000,5","id","1");
```

Query yang dihasilkan:

```sql
UPDATE `players` SET `players`.`money`='10000',`players`.`level`='5' WHERE `players`.`id`='1';
```

**Menggunakan beberapa kondisi:**

```c
SQL_Update("players","money","10000","id,level","1,5");
```

Query yang dihasilkan: 

```sql
UPDATE `players` SET `players`.`money`='10000' WHERE `players`.`id`='1' AND `players`.`level`='5';
```

**Menggunakan OR:**

```c
SQL_Update("players","money","10000","id,level","1,5",S_SQL_CONDITION_OR);
```

Query yang dihasilkan: 

```sql
UPDATE `players` SET `players`.`money`='10000' WHERE `players`.`id`='1' OR `players`.`level`='5';
```

**Menggunakan operator khusus:**

S_SQL mendukung beberapa operator berikut:

| Operator | Fungsi |
|---|---|
| `=` | Sama dengan |
| `!=` | Tidak sama dengan |
| `<>` | Tidak sama dengan |
| `>` | Lebih besar |
| `<` | Lebih kecil |
| `>=` | Lebih besar atau sama dengan |
| `<=` | Lebih kecil atau sama dengan |
| `LIKE` | Pencarian berdasarkan pola |

Contoh:

```c
SQL_Update("players","money","10000","level","5",S_SQL_CONDITION_AND,.condition_operator=">=");
```

Query yang dihasilkan: 

```sql
UPDATE `players` SET `players`.`money` = '10000' WHERE `players`.`id` = '1' OR `players`.`level` = '5';
```

### 3. SQL_Select

Digunakan untuk menjalankan query pengambilan data.

**Syntax:**

```c
SQL_Select(const table[],const data[],const condition[] = "",const condition_value[] = "",E_SQL_CONDITION:condition_type = S_SQL_CONDITION_AND,limit = S_SQL_UNDEFINED_INT,offset = S_SQL_UNDEFINED_INT,const condition_operator[] = "=");
```

**Contoh sederhana:**

```c
SQL_Select("players","id,name,money");
```

Query yang dihasilkan:

```sql
SELECT `id`,`name`,`money` FROM `players`;
```

**Menggunakan kondisi:**

```c
SQL_Select("players","id,name,money","id","1");
```

Query:

```sql
SELECT `id`,`name`,`money` FROM `players` WHERE `players`.`id`='1';
```

**Menggunakan LIMIT:**

```c
SQL_Select("players","*",.limit=10);
```

Query:

```sql
SELECT * FROM `players` LIMIT 10;
```

**Menggunakan OFFSET:**

```c
SQL_Select("players","*",.limit=10,.offset=20);
```

Query:

```sql
SELECT * FROM `players` LIMIT 10 OFFSET 20;
```

---

## 🧩 Query Formatting System

Selain dapat menggunakan fungsi bawaan, anda juga dapat membuat fungsi query anda sendiri menggunakan template dan memasukkan data secara dinamis.

### 1. S_SQL_RegisterFormatString

Digunakan untuk mendaftarkan sebuah string dengan nama alias tertentu.

```c
S_SQL_RegisterFormatString(const value[],const saveAs[]);
```

Contoh:

```c
S_SQL_RegisterFormatString("players", "table");
S_SQL_RegisterFormatString("David", "player_name");
```

### 2. S_SQL_RegisterFormatInt

Sama seperti `S_SQL_RegisterFormatString`, bedanya ini untuk integer.

```c
S_SQL_RegisterFormatInt(
    value,
    const saveAs[]
);
```

Contoh:

```c
S_SQL_RegisterFormatInt(100, "player_id");
S_SQL_RegisterFormatInt(5000, "money");
```

### 3. S_SQL_FormatQuery

Digunakan untuk membangun query berdasarkan template yang sudah disiapkan. Contoh: 

```c
stock SQL_FindName(const table[],const name[])
{
    S_SQL_RegisterFormatString(table, "table");
    S_SQL_RegisterFormatString(name, "name");
    new query[SQL_QUERY_SIZE];
    format(query,sizeof query,"%s",S_SQL_FormatQuery("SELECT * FROM [Table:<table>] WHERE name = [EnterString:<name>]"));
    print(query);
    return 1;
}

public OnGamemodeInit()
{
    SQL_FindName("players","David");
    return 1;
}
```
Hasil:
```sql
SELECT * FROM `players` WHERE name = 'David'
```

### 4. S_SQL_FormatQueryTo

Sama seperti `S_SQL_FormatQuery`, naun jika `S_SQL_FormatQuery` langsung mengembalikan hasil Querynya, `S_SQL_FormatQueryTo` menyimpan hasil Query pada variable.

```c
stock SQL_SelectTable(const table[])
{
    S_SQL_RegisterFormatString(table, "table");
    new query[SQL_QUERY_SIZE];
    S_SQL_FormatQueryTo(query,sizeof query,"SELECT * FROM [Table:<table>]");
    print(query);
    return 1;
}

public OnGamemodeInit()
{
    SQL_SelectTable("players");
    return 1;
}
```
Hasil: 
```sql
SELECT * FROM `players`
```

Fungsi ini mengembalikan `true` jika berhasil dan `false` jika terjadi kesalahan.

### 5. Format Directives

Berikut merupakan directive yang tersedia dalam sistem formatting `S_SQL`.

| Directive | Kegunaan |
|---|---|
| `[Table:<alias>]` | Memasukkan nama tabel yang sudah terdaftar |
| `[EnterInt:<alias>]` | Memasukkan langsung nilai integer |
| `[EnterString:<alias>]` | Memasukkan langsung string dengan escaping |
| `[EnterUnsigned:<alias>]` | Memasukkan angka non-negatif |
| `[DataUpdateFormat:<columns,values>]` | Membentuk pasangan kolom dan value untuk UPDATE |
| `[ConditionFormat:<columns,values,type,operator>]` | Membentuk kondisi WHERE |
| `[ColumnListFormat:<alias>]` | Membentuk daftar kolom |
| `[InsertFormat:<columns,values>]` | Membentuk daftar kolom dan VALUES untuk INSERT |
| `[IfStringHasValue:<var1,var2,...>]{CODE}` | CODE berjalan jika var1, var2, dan seterusnya memiliki nilai string(Tidak kosong) |
| `[IfIntHasValue:<var1,var2,...>]{}` | CODE berjalan jika var1, var2, dan seterusnya memiliki nilai(Tidak kosong) |

**Contoh penggunaan conditional directive:**

```c
S_SQL_RegisterFormatString("players", "table");
S_SQL_RegisterFormatString("name", "column");
S_SQL_RegisterFormatString("David", "name");
new query[SQL_QUERY_SIZE];
S_SQL_FormatQueryTo(query,sizeof query,"SELECT * FROM [Table:<table>] [IfStringHasValue:<name>]{WHERE [EnterString:<column>] = '[EnterString:<name>]'}");
```
Hasil: 
```sql
SELECT * FROM `players` WHERE `name` = 'David'
```

Conditional directive memungkinkan bagian query ditambahkan hanya ketika data yang dibutuhkan tersedia.

### 6. Conditional Formatting

S_SQL juga menyediakan conditional formatting untuk menyusun query yang lebih dinamis.

Contohnya:

```c
S_SQL_RegisterFormatString("players","table");
S_SQL_RegisterFormatString("id","condition");
S_SQL_RegisterFormatString("1","condition_value");
new query[SQL_QUERY_SIZE];
S_SQL_FormatQueryTo(query,sizeof query,"SELECT * FROM [Table:<table>] [IfStringHasValue:<condition,condition_value>]{WHERE [ConditionFormat:<condition,condition_value>]}");
```
Hasil: 
```sql
SELECT * FROM `players` WHERE `players`.`id`='1'
```

---

## ⚠️ Important Notes

- Pastikan koneksi MySQL sudah tersedia sebelum menjalankan query.
- Pastikan seluruh dependencies sudah terpasang.
- Jangan menggunakan S_SQL sebelum meng-include PawnPlus dan a_mysql.
- Perhatikan kapasitas buffer ketika membuat query yang panjang.
- Gunakan `WHERE` pada UPDATE jika hanya ingin mengubah data tertentu.
- `SQL_Select` tidak menyediakan row fetching secara langsung.
- Fungsi query bawaan menunggu hasil eksekusi melalui mekanisme Task dari PawnPlus.

---

## 📄 License

S_SQL is licensed under the MIT License.

See [LICENSE](LICENSE) for more information.

## 🤝 Contributing

Contributions, bug reports, and suggestions are welcome!

If you find an issue or have an idea to improve S_SQL, feel free to open an issue or submit a pull request.

## 👨‍💻 Author

**syahbiCH**

GitHub: [@syahbiCH](https://github.com/syahbiCH)

Repository: [S_SQL](https://github.com/syahbiCH/S_SQL)

---