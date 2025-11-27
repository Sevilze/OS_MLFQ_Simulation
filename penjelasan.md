# Simulasi Load Balancer Web Server - Dokumen Penjelasan Video

## Pendahuluan dan Gambaran Umum Proyek

Proyek ini mengimplementasikan simulasi dari scheduler sistem operasi time-sharing menggunakan algoritma Multi-Level Feedback Queue (MLFQ). Simulasi ini dimodelkan berdasarkan penjadwalan web server seperti Apache, di mana request web yang masuk diproses berdasarkan perilaku dan konsumsi sumber daya mereka. Konsep utamanya adalah request yang tampak interaktif atau I/O-bound harus mendapatkan perlakuan prioritas, sementara request yang CPU-intensive secara bertahap diprioritaskan lebih rendah untuk memastikan distribusi sumber daya yang adil.

Tujuan utama proyek ini adalah mendemonstrasikan bagaimana sistem operasi mengelola beberapa proses yang bersaing melalui penjadwalan yang cerdas. Dengan menggunakan signal dan timer, kita menciptakan simulasi realistis tentang bagaimana kernel akan menangani preemption proses, penyesuaian prioritas, dan pencegahan starvation tanpa benar-benar memodifikasi kernel itu sendiri.

Simulasi ini berjalan sepenuhnya di user space menggunakan mekanisme signal UNIX untuk meniru perilaku timer interrupt hardware yang digunakan oleh scheduler sistem operasi sesungguhnya. Pendekatan ini memungkinkan kita untuk mempelajari konsep penjadwalan OS tanpa memerlukan akses ke kernel space.

## Memahami Multi-Level Feedback Queue

Algoritma MLFQ scheduler adalah salah satu algoritma penjadwalan terpenting dalam desain sistem operasi. Berbeda dengan algoritma yang lebih sederhana seperti First-Come-First-Serve atau Round Robin, MLFQ berusaha mempelajari perilaku proses saat mereka dieksekusi dan menyesuaikan prioritas mereka sesuai dengan perilaku tersebut.

Dalam implementasi kita, ada empat level prioritas yang diberi nomor dari 0 hingga 3, di mana level 0 mewakili prioritas tertinggi dan level 3 mewakili prioritas terendah. Ketika request web baru tiba di sistem, ia secara otomatis ditempatkan di antrian prioritas tertinggi pada level 0. Pilihan desain ini mencerminkan asumsi bahwa kita harus memberikan setiap proses kesempatan untuk membuktikan dirinya sebagai job pendek atau interaktif sebelum membuat penilaian tentang kebutuhan sumber dayanya.

Prinsip fundamental di balik MLFQ adalah bahwa jika sebuah proses menggunakan seluruh time slice-nya tanpa melakukan operasi I/O apapun, proses tersebut kemungkinan adalah proses CPU-bound yang akan terus membutuhkan waktu prosesor. Proses seperti itu diturunkan ke antrian prioritas lebih rendah. Sebaliknya, jika sebuah proses secara sukarela melepaskan CPU sebelum time slice-nya habis, biasanya karena perlu menunggu I/O, proses tersebut dianggap interaktif dan mempertahankan atau bahkan mendapatkan prioritas.

Algoritma MLFQ memiliki beberapa aturan utama. Pertama, jika prioritas A lebih tinggi dari prioritas B, maka A berjalan dan B tidak berjalan. Kedua, jika prioritas A sama dengan prioritas B, A dan B berjalan dalam round-robin menggunakan time slice dari level antrian yang diberikan. Ketiga, ketika sebuah job memasuki sistem, ia ditempatkan di prioritas tertinggi. Keempat, setelah sebuah job menggunakan alokasi waktunya pada level yang diberikan, prioritasnya dikurangi. Kelima, setelah beberapa periode waktu S, semua job dalam sistem dipindahkan ke antrian teratas untuk mencegah starvation.

## Arsitektur Signal dan Implementasi Timer

Inti dari simulasi ini terletak pada penggunaan signal UNIX untuk menciptakan lingkungan time-sharing. Kita menggunakan tiga signal berbeda, masing-masing melayani tujuan spesifik dalam mekanisme penjadwalan.

Signal pertama adalah SIGALRM, yang aktif setiap 10 milidetik. Signal ini mewakili quantum timer dan mensimulasikan timer interrupt hardware yang digunakan sistem operasi nyata untuk preempt proses yang berjalan. Ketika signal ini diterima, scheduler memeriksa apakah request yang sedang berjalan telah menyelesaikan pekerjaannya. Jika belum, request tersebut di-preempt dan ditempatkan kembali ke antrian yang sesuai berdasarkan perilakunya.

Signal kedua adalah SIGUSR2, yang mewakili event penyelesaian I/O. Di web server nyata, request sering perlu menunggu data dari disk, response jaringan, atau query database. Ketika sebuah request melakukan I/O, ia block dan mengizinkan request lain untuk berjalan. Setelah I/O selesai, signal handler meningkatkan prioritas request kembali ke antrian prioritas tertinggi. Mekanisme ini memastikan bahwa request interaktif, yang sering melakukan operasi I/O, menerima layanan responsif.

Signal ketiga adalah SIGPROF, yang aktif setiap 1000 milidetik. Signal ini memicu priority boost untuk semua request dalam sistem. Boost periodik sangat penting untuk mencegah starvation, yaitu kondisi di mana proses prioritas rendah tidak pernah mendapat kesempatan untuk dieksekusi karena proses prioritas tinggi terus menerus tiba. Dengan secara periodik memindahkan semua request kembali ke antrian prioritas tertinggi, kita menjamin bahwa setiap request pada akhirnya akan menerima waktu CPU terlepas dari berapa lama ia berada dalam sistem.

Penggunaan signal dalam simulasi ini memungkinkan kita untuk mendemonstrasikan konsep interrupt-driven scheduling tanpa memerlukan akses ke hardware timer yang sebenarnya. Fungsi setitimer yang digunakan untuk mengatur timer periodik memanfaatkan fasilitas POSIX yang tersedia di sebagian besar sistem UNIX-like.

## Struktur Proyek dan Organisasi File

Proyek ini diorganisir dalam struktur direktori yang jelas dan modular untuk memisahkan berbagai komponen berdasarkan fungsinya.

Direktori include berisi semua file header yang mendefinisikan interface dan struktur data. File config.h berisi konstanta konfigurasi. File request.h mendefinisikan struktur web request. File queue.h mendefinisikan struktur antrian. File mlfq.h mendefinisikan interface scheduler. File signals.h mendefinisikan deklarasi penanganan signal.

Direktori src berisi semua implementasi source code. File main.c adalah entry point utama simulasi. File queue.c mengimplementasikan operasi antrian. File request.c mengelola request web. File mlfq.c mengimplementasikan algoritma scheduler MLFQ. File signals.c mengimplementasikan handler signal.

Direktori obj berisi file object hasil kompilasi. Makefile mengotomatisasi proses build proyek.

## Penjelasan File config.h

File config.h berfungsi sebagai pusat konfigurasi untuk seluruh simulasi. Semua parameter yang dapat dikonfigurasi didefinisikan di sini menggunakan preprocessor directive define, memungkinkan perubahan mudah tanpa memodifikasi kode implementasi.

Konstanta MLFQ_LEVELS didefinisikan dengan nilai 4, menentukan jumlah level prioritas dalam scheduler. Level 0 adalah prioritas tertinggi dan level 3 adalah prioritas terendah. Pemilihan empat level memberikan keseimbangan antara granularitas penjadwalan dan kompleksitas implementasi.

Konstanta TIME_QUANTUM_MS didefinisikan dengan nilai 10, menetapkan time quantum dasar dalam milidetik. Ini adalah durasi minimum yang diberikan kepada sebuah proses sebelum scheduler mempertimbangkan preemption. Nilai 10 milidetik dipilih untuk memberikan responsivitas yang baik sambil menghindari overhead context switch yang berlebihan.

Konstanta BOOST_INTERVAL_MS didefinisikan dengan nilai 1000, menentukan interval priority boost periodik dalam milidetik. Setiap detik, semua request dipindahkan ke prioritas tertinggi untuk mencegah starvation.

Konstanta MAX_REQUESTS didefinisikan dengan nilai 100, membatasi jumlah maksimum request yang dapat ditangani secara bersamaan. Batasan ini mencegah alokasi memori yang tidak terbatas.

Konstanta QUANTUM_MULTIPLIER didefinisikan dengan nilai 2, menentukan faktor pengali untuk time slice di setiap level prioritas. Level 0 mendapatkan 10ms, level 1 mendapatkan 20ms, level 2 mendapatkan 40ms, dan level 3 mendapatkan 80ms.

Konstanta BURST_THRESHOLD didefinisikan dengan nilai 3, menentukan jumlah CPU burst sebelum sebuah request diturunkan prioritasnya. Jika sebuah request menggunakan penuh time slice-nya sebanyak 3 kali berturut-turut, ia dianggap CPU-bound dan diturunkan ke level berikutnya.

File ini juga mendefinisikan dua enumeration type. Enumeration request_type_t mendefinisikan tiga jenis request yaitu REQUEST_STATIC untuk konten statis, REQUEST_DYNAMIC untuk konten dinamis, dan REQUEST_COMPUTE untuk komputasi berat. Enumeration request_state_t mendefinisikan empat state request yaitu STATE_READY, STATE_RUNNING, STATE_BLOCKED, dan STATE_COMPLETED.

## Penjelasan File request.h dan request.c

File request.h mendefinisikan struktur data web_request_t yang merepresentasikan satu request web yang disimulasikan dengan properti penjadwalan MLFQ.

Struktur web_request_t berisi beberapa field penting. Field pid menyimpan Process ID dari request handler meskipun dalam simulasi ini tidak digunakan secara aktif. Field request_id adalah identifier unik untuk setiap request. Field priority_level menyimpan level prioritas saat ini dengan rentang 0 sampai 3 di mana 0 adalah tertinggi. Field cpu_bursts melacak jumlah CPU burst yang telah dikonsumsi, digunakan untuk menentukan kapan request harus diturunkan prioritasnya. Field total_cpu_time melacak total waktu CPU yang digunakan dalam satuan quantum.

Field type menyimpan jenis request menggunakan enumeration request_type_t. Field state menyimpan state saat ini menggunakan enumeration request_state_t.

Struktur ini juga berisi informasi timing yang lengkap. Field arrival_time mencatat kapan request tiba. Field start_time mencatat kapan request pertama kali mulai dieksekusi. Field completion_time mencatat kapan request selesai. Field wait_time_ms menyimpan total waktu menunggu. Field turnaround_time_ms menyimpan total waktu dari kedatangan hingga penyelesaian. Field response_time_ms menyimpan waktu dari kedatangan hingga eksekusi pertama.

Field queue_node adalah pointer ke node dalam antrian prioritas, memungkinkan penghapusan cepat dari posisi mana pun dalam antrian. Field work_remaining menyimpan unit kerja yang tersisa. Field io_probability menyimpan probabilitas I/O dengan rentang 0 sampai 100.

File request.c mengimplementasikan fungsi-fungsi untuk mengelola request. Fungsi timespec_diff_ms menghitung perbedaan waktu dalam milidetik antara dua titik waktu menggunakan struktur timespec. Fungsi get_current_time mendapatkan waktu saat ini menggunakan clock_gettime dengan CLOCK_MONOTONIC yang memberikan waktu yang monoton meningkat dan tidak terpengaruh oleh perubahan waktu sistem.

Fungsi request_create membuat request baru dengan parameter request_id dan type. Fungsi ini mengalokasikan memori, menginisialisasi semua field ke nilai default, dan mengatur jumlah kerja serta probabilitas I/O berdasarkan jenis request. Request STATIC mendapatkan 5 sampai 14 unit kerja dengan 60 persen probabilitas I/O. Request DYNAMIC mendapatkan 15 sampai 34 unit kerja dengan 40 persen probabilitas I/O. Request COMPUTE mendapatkan 30 sampai 59 unit kerja dengan 10 persen probabilitas I/O.

Fungsi request_get_time_slice menghitung time slice untuk request berdasarkan level prioritasnya. Time slice dikalikan dengan QUANTUM_MULTIPLIER untuk setiap level, sehingga request di level lebih rendah mendapatkan time slice lebih panjang.

Fungsi request_print_stats menampilkan statistik lengkap untuk sebuah request termasuk jenis, state, level prioritas, CPU burst, waktu CPU total, response time, wait time, dan turnaround time.

## Penjelasan File queue.h dan queue.c

File queue.h mendefinisikan struktur data antrian yang digunakan untuk mengelola request di setiap level prioritas. Implementasi menggunakan doubly-linked list untuk memungkinkan operasi yang efisien.

Struktur list_node_t adalah node dalam linked list yang berisi pointer ke web_request_t, pointer ke node berikutnya, dan pointer ke node sebelumnya. Penggunaan doubly-linked list memungkinkan penghapusan O(1) dari posisi mana pun dalam antrian ketika kita memiliki pointer langsung ke node tersebut.

Struktur queue_t merepresentasikan satu antrian prioritas yang berisi pointer ke head dan tail dari linked list, count yang melacak jumlah item dalam antrian, dan level yang menunjukkan level prioritas yang diwakili oleh antrian ini.

File queue.c mengimplementasikan semua operasi antrian. Fungsi queue_init menginisialisasi antrian kosong dengan head dan tail NULL, count 0, dan level yang diberikan. Fungsi queue_destroy membebaskan semua node dalam antrian dengan iterasi dari head ke tail.

Fungsi queue_is_empty memeriksa apakah antrian kosong dengan memeriksa apakah q adalah NULL atau count adalah 0. Fungsi queue_size mengembalikan jumlah item dalam antrian.

Fungsi queue_enqueue menambahkan request ke akhir antrian. Fungsi ini mengalokasikan node baru, mengatur pointer-nya, dan memperbarui tail antrian. Yang penting, fungsi ini juga menyimpan referensi ke node dalam field queue_node dari request untuk memungkinkan penghapusan cepat nanti.

Fungsi queue_dequeue menghapus dan mengembalikan request dari depan antrian. Fungsi ini memperbarui head, membebaskan node, dan menghapus referensi queue_node dari request.

Fungsi queue_peek melihat request di depan antrian tanpa menghapusnya, berguna untuk memeriksa request berikutnya tanpa mengubah state antrian.

Fungsi queue_remove menghapus request tertentu dari posisi mana pun dalam antrian. Fungsi ini menggunakan pointer queue_node yang disimpan dalam request untuk langsung mengakses node dan memperbarui pointer prev dan next dari node tetangga. Operasi ini adalah O(1) karena kita tidak perlu mencari node dalam antrian.

Fungsi queue_print menampilkan isi antrian untuk debugging, menunjukkan level, jumlah item, dan daftar request dengan ID dan prioritasnya.

## Penjelasan File mlfq.h dan mlfq.c

File mlfq.h mendefinisikan interface untuk scheduler MLFQ dan struktur data terkait.

Struktur sched_metrics_t menyimpan metrik penjadwalan termasuk total_requests untuk jumlah total request, completed_requests untuk request yang selesai, total_wait_time_ms untuk akumulasi waktu tunggu, total_turnaround_time_ms untuk akumulasi turnaround time, total_response_time_ms untuk akumulasi response time, context_switches untuk jumlah perpindahan konteks, priority_boosts untuk jumlah peningkatan prioritas, dan priority_demotions untuk jumlah penurunan prioritas.

Struktur mlfq_scheduler_t adalah struktur utama scheduler yang berisi array queues dengan ukuran MLFQ_LEVELS untuk antrian prioritas, pointer current ke request yang sedang berjalan, array requests untuk semua request dengan ukuran MAX_REQUESTS, request_count untuk jumlah request, metrics untuk statistik penjadwalan, running sebagai flag apakah scheduler berjalan, dan boost_counter untuk melacak priority boost.

File mlfq.c mengimplementasikan algoritma scheduler MLFQ. Fungsi mlfq_init menginisialisasi scheduler dengan membuat semua antrian prioritas, mengatur pointer current ke NULL, menghapus array request, dan menginisialisasi metrik ke nol.

Fungsi mlfq_destroy membersihkan scheduler dengan menghancurkan semua antrian dan membebaskan semua request yang dialokasikan.

Fungsi mlfq_start dan mlfq_stop mengontrol lifecycle scheduler dengan mengatur flag running.

Fungsi mlfq_add_request menambahkan request baru ke scheduler. Request baru selalu dimulai di level prioritas 0 tertinggi. Fungsi ini menyimpan referensi request, menaikkan total_requests, mengatur priority_level dan state, lalu memasukkan request ke antrian level 0.

Fungsi mlfq_remove_request menghapus request dari scheduler, termasuk menghapus dari antrian saat ini jika ada dan mengosongkan pointer current jika request ini yang sedang berjalan.

Fungsi mlfq_select_next memilih request berikutnya untuk dijalankan. Fungsi ini iterasi melalui antrian prioritas dari tertinggi ke terendah dan memilih request pertama yang ditemukan dari antrian non-kosong tertinggi. Ketika request dipilih, response time dicatat jika ini adalah eksekusi pertama, state diubah ke STATE_RUNNING, dan context_switches ditingkatkan.

Fungsi mlfq_yield menangani kasus ketika request secara sukarela melepaskan CPU, misalnya untuk I/O. Request dikembalikan ke antrian pada level prioritas yang sama.

Fungsi mlfq_preempt menangani preemption ketika quantum habis. Fungsi ini meningkatkan cpu_bursts dan total_cpu_time. Jika cpu_bursts mencapai BURST_THRESHOLD, request diturunkan prioritasnya dan burst counter di-reset. Request kemudian dikembalikan ke antrian.

Fungsi mlfq_demote menurunkan prioritas request ke level berikutnya jika belum di level terendah. Metrik priority_demotions ditingkatkan.

Fungsi mlfq_boost_priority meningkatkan prioritas single request ke level 0, biasanya setelah penyelesaian I/O. Request dihapus dari antrian saat ini dan ditambahkan ke antrian level 0.

Fungsi mlfq_boost_all melakukan priority boost periodik untuk semua request. Semua request dari level 1 sampai 3 dipindahkan ke level 0 dan burst counter di-reset. Ini mencegah starvation dengan memberikan semua request kesempatan berkala untuk dieksekusi di prioritas tinggi.

Fungsi mlfq_complete_request menandai request sebagai selesai, mencatat completion_time dan turnaround_time, dan memperbarui metrik aggregate.

Fungsi mlfq_print_metrics dan mlfq_print_state menampilkan laporan metrik dan state scheduler untuk monitoring dan debugging.

## Penjelasan File signals.h dan signals.c

File signals.h mendeklarasikan interface untuk penanganan signal yang mengimplementasikan mekanisme time-sharing.

File signals.c mengimplementasikan handler signal dan manajemen timer. File ini menggunakan variabel global untuk state yang diperlukan oleh signal handler karena signal handler tidak dapat menerima parameter user-defined.

Variabel g_scheduler adalah pointer ke scheduler global yang digunakan oleh signal handler. Variabel g_quantum_expired, g_io_complete, dan g_boost_needed adalah flag volatile sig_atomic_t yang diatur oleh signal handler dan diperiksa oleh main loop. Penggunaan volatile sig_atomic_t menjamin bahwa akses ke variabel ini adalah atomic dan compiler tidak akan mengoptimalkan pembacaan variabel.

Fungsi sigalrm_handler adalah handler untuk SIGALRM yang dipanggil setiap 10ms. Handler ini hanya mengatur flag g_quantum_expired ke 1 tanpa melakukan pemrosesan kompleks karena signal handler harus sesingkat mungkin untuk menghindari masalah reentrancy.

Fungsi sigusr2_handler adalah handler untuk SIGUSR2 yang mengatur flag g_io_complete. Signal ini digunakan untuk mensimulasikan penyelesaian operasi I/O.

Fungsi sigprof_handler adalah handler untuk SIGPROF yang mengatur flag g_boost_needed. Signal ini dipanggil setiap 1000ms untuk memicu priority boost.

Fungsi signals_init menginisialisasi semua signal handler menggunakan sigaction yang memberikan kontrol lebih baik dibanding signal. Flag SA_RESTART digunakan agar system call yang terinterupsi secara otomatis di-restart.

Fungsi signals_cleanup mengembalikan handler default dan menghentikan semua timer.

Fungsi timer_setup_quantum mengatur timer SIGALRM menggunakan setitimer dengan ITIMER_REAL. Timer ini mengirim SIGALRM setiap TIME_QUANTUM_MS milidetik berdasarkan waktu wall-clock.

Fungsi timer_setup_boost mengatur timer SIGPROF menggunakan setitimer dengan ITIMER_PROF. Timer ini mengirim SIGPROF setiap BOOST_INTERVAL_MS milidetik berdasarkan waktu CPU profiling.

Fungsi timer_stop_all menghentikan semua timer dengan mengatur nilai timer ke nol.

Fungsi signal_io_complete mengirim signal SIGUSR2 ke proses tertentu atau ke diri sendiri menggunakan raise.

Fungsi-fungsi is_quantum_expired, is_io_complete, dan is_boost_needed memeriksa flag yang diatur oleh signal handler. Fungsi clear_quantum_flag, clear_io_flag, dan clear_boost_flag mengosongkan flag setelah diproses. Pemisahan antara pengaturan flag di signal handler dan pemrosesan di main loop adalah pola desain yang aman untuk menghindari masalah concurrency dengan signal handler.

## Penjelasan File main.c

File main.c adalah entry point utama simulasi dan mengandung main loop penjadwalan.

Variabel global scheduler adalah instance mlfq_scheduler_t yang digunakan oleh seluruh simulasi. Variabel simulation_running adalah flag volatile sig_atomic_t untuk mengontrol kapan simulasi harus berhenti.

Fungsi sigint_handler menangani SIGINT yang dikirim ketika user menekan Ctrl+C, mengatur simulation_running ke 0 untuk menghentikan simulasi dengan bersih.

Fungsi print_usage menampilkan informasi penggunaan program termasuk opsi command line yang tersedia.

Fungsi create_requests membuat dan menginisialisasi request web berdasarkan jumlah yang diminta. Setiap request diberi jenis secara random dengan distribusi 30 persen STATIC, 40 persen DYNAMIC, dan 30 persen COMPUTE. Request dibuat menggunakan request_create dan ditambahkan ke scheduler menggunakan mlfq_add_request.

Fungsi simulate_io_event mensimulasikan event I/O untuk request yang sedang berjalan. Berdasarkan io_probability dari request, fungsi ini secara random memutuskan apakah I/O terjadi. Jika ya, state request diubah ke STATE_BLOCKED dan signal SIGUSR2 dikirim untuk mensimulasikan penyelesaian I/O asinkron.

Fungsi process_signals memproses flag signal dalam main loop. Jika quantum expired, request saat ini diproses dengan mengurangi work_remaining, meningkatkan total_cpu_time, secara random mensimulasikan I/O, memeriksa penyelesaian, dan melakukan preemption jika masih berjalan. Jika I/O complete, request yang blocked di-boost ke prioritas tertinggi. Jika boost needed, semua request di-boost.

Fungsi all_requests_completed memeriksa apakah semua request telah selesai dengan iterasi melalui semua request dan memeriksa state-nya.

Fungsi print_request_stats menampilkan statistik individual untuk setiap request setelah simulasi selesai.

Fungsi run_simulation adalah main loop simulasi. Fungsi ini mencatat waktu mulai, memulai scheduler, mengatur timer quantum dan boost, lalu masuk ke loop utama. Dalam setiap iterasi, fungsi memeriksa waktu yang berlalu, memeriksa apakah semua request selesai, memproses signal pending, memilih request berikutnya jika tidak ada yang berjalan, menampilkan progress jika verbose, dan tidur sebentar untuk mencegah CPU spinning. Loop berhenti ketika waktu simulasi tercapai, semua request selesai, atau user menekan Ctrl+C.

Fungsi main adalah entry point program. Fungsi ini mem-parse command line arguments menggunakan getopt untuk opsi -n, -t, -v, dan -h. Kemudian menampilkan banner dan konfigurasi, menginisialisasi random seed, mengatur SIGINT handler, menginisialisasi scheduler dan signal, membuat request, menjalankan simulasi, menampilkan statistik akhir, dan membersihkan resources.

## Penjelasan Makefile

Makefile mengotomatisasi proses build proyek menggunakan GNU Make.

Variabel CC diatur ke gcc sebagai compiler C. Variabel CFLAGS berisi flag compiler termasuk Wall untuk semua warning, Wextra untuk warning tambahan, pedantic untuk kepatuhan standar ketat, std c11 untuk standar C11, dan g untuk informasi debug. Variabel LDFLAGS berisi lrt untuk linking dengan library realtime yang diperlukan untuk fungsi clock.

Variabel direktori SRC_DIR, INC_DIR, OBJ_DIR, dan BIN_DIR mengorganisir lokasi file. Variabel TARGET adalah nama executable output yaitu webserver_sim.

Variabel SRCS mendaftar semua file source dan OBJS mendefinisikan file object yang sesuai menggunakan substitusi pattern. Variabel HDRS mendaftar semua file header.

Target all adalah target default yang membangun executable. Target $(OBJ_DIR) membuat direktori object jika belum ada. Target $(TARGET) melakukan linking file object untuk membuat executable. Target $(OBJ_DIR)/%.o adalah pattern rule untuk mengompilasi file source ke object.

Target clean menghapus build artifacts. Target distclean melakukan clean plus menghapus file log. Target run menjalankan simulasi dengan setting default. Target run-verbose menjalankan dengan output verbose. Target run-custom menjalankan dengan 20 request selama 15 detik.

Target debug menambahkan flag DEBUG dan menonaktifkan optimisasi. Target release menambahkan optimisasi O2 dan mendefinisikan NDEBUG. Target help menampilkan bantuan untuk semua target yang tersedia.

Deklarasi PHONY memastikan target-target ini selalu dieksekusi meskipun ada file dengan nama yang sama.

## Jenis Request dan Simulasi Workload

Untuk menciptakan simulasi yang realistis, kita memodelkan tiga jenis request web yang berbeda yang mungkin diterima server.

Request STATIC merepresentasikan request untuk konten statis seperti halaman HTML, gambar, atau file CSS. Request ini biasanya membutuhkan pemrosesan CPU minimal dan sering menunggu disk I/O. Dalam simulasi kita, request static memiliki antara 5 dan 14 unit kerja dan 60 persen probabilitas melakukan I/O selama setiap quantum. Karakteristik ini mencerminkan kenyataan bahwa mengambil file statis dari disk melibatkan banyak waktu tunggu I/O.

Request DYNAMIC merepresentasikan request yang membutuhkan pemrosesan server-side, seperti script PHP atau API call. Request ini membutuhkan lebih banyak waktu CPU daripada request static tetapi masih melakukan I/O dalam jumlah moderat untuk query database atau panggilan layanan eksternal. Request dynamic memiliki antara 15 dan 34 unit kerja dan 40 persen probabilitas melakukan I/O. Jenis ini mewakili sebagian besar traffic web modern di mana konten dihasilkan secara dinamis.

Request COMPUTE merepresentasikan tugas komputasi berat seperti pembuatan laporan, analisis data, atau kalkulasi kompleks. Request ini CPU-intensive dan jarang melakukan operasi I/O. Request compute memiliki antara 30 dan 59 unit kerja dan hanya 10 persen probabilitas melakukan I/O. Request jenis ini akan cenderung diturunkan prioritasnya karena menggunakan penuh time slice mereka.

Distribusi probabilitas dalam simulasi yaitu 30 persen STATIC, 40 persen DYNAMIC, dan 30 persen COMPUTE mencerminkan campuran workload yang realistis di mana sebagian besar request membutuhkan pemrosesan dinamis, dengan porsi signifikan untuk konten statis dan komputasi berat.

## Algoritma Penjadwalan Secara Detail

Ketika simulasi dimulai, semua request dibuat dan ditempatkan di antrian prioritas tertinggi. Scheduler kemudian memasuki main loop-nya, yang berlanjut sampai semua request selesai atau waktu simulasi habis.

Selama setiap iterasi main loop, scheduler pertama memeriksa signal pending. Jika quantum timer telah expired, request saat ini di-preempt. Scheduler meningkatkan burst counter request dan mengurangi remaining work-nya. Jika burst counter mencapai threshold 3, request diturunkan ke level prioritas lebih rendah dan burst counter di-reset. Ini memastikan bahwa request CPU-bound secara bertahap bergerak ke prioritas lebih rendah.

Jika signal penyelesaian I/O telah diterima, scheduler menemukan request yang blocked dan mem-boost mereka ke antrian prioritas tertinggi. Boost ini mencerminkan perilaku dunia nyata di mana proses I/O-bound harus menerima response time cepat karena mereka biasanya interaktif.

Jika signal boost periodik telah diterima, semua request di semua antrian dipindahkan ke antrian prioritas tertinggi. Ini mencegah starvation dan memberikan request long-running kesempatan periodik untuk membuat progress.

Setelah memproses signal, jika tidak ada request yang sedang berjalan, scheduler memilih request berikutnya untuk dijalankan. Ia iterasi melalui antrian prioritas dari tertinggi ke terendah dan memilih request pertama yang ditemukannya. Ini memastikan bahwa request prioritas tinggi selalu berjalan sebelum request prioritas rendah.

Ketika request dipilih untuk berjalan, scheduler mencatat context switch dalam metrik. Jika ini adalah pertama kalinya request dieksekusi, response time dicatat sebagai perbedaan antara waktu saat ini dan waktu kedatangan request.

## Alokasi Time Slice

Aspek penting dari MLFQ adalah bahwa level prioritas berbeda menerima panjang time slice yang berbeda. Dalam implementasi kita, base time quantum adalah 10 milidetik untuk level prioritas tertinggi. Setiap level berikutnya menggandakan time slice, sehingga level 1 menerima 20 milidetik, level 2 menerima 40 milidetik, dan level 3 menerima 80 milidetik.

Pilihan desain ini memiliki implikasi penting. Request prioritas tinggi, yang diasumsikan interaktif, mendapatkan time slice pendek yang memungkinkan keputusan penjadwalan sering dan perilaku responsif. Pengguna berinteraksi dengan sistem mengharapkan feedback cepat, dan time slice pendek memungkinkan scheduler untuk sering berpindah antara request interaktif.

Request prioritas rendah, yang diasumsikan sebagai batch job CPU-bound, mendapatkan time slice lebih panjang yang mengurangi overhead context switching dan memungkinkan mereka membuat progress signifikan ketika mereka mendapat jadwal. Karena request ini tidak membutuhkan responsivitas tinggi, time slice lebih panjang lebih efisien.

Pengali 2 untuk setiap level menciptakan pertumbuhan eksponensial dalam time slice, yang memberikan perbedaan signifikan antara perilaku penjadwalan untuk request interaktif dan batch.

## Metrik dan Pengukuran Performa

Simulasi mengumpulkan beberapa metrik untuk mengevaluasi performa scheduler.

Response time mengukur berapa lama request menunggu dari kedatangan hingga pertama kali menerima waktu CPU. Metrik ini sangat penting untuk workload interaktif di mana pengguna mengharapkan feedback segera. Scheduler yang baik harus meminimalkan response time rata-rata, terutama untuk request pendek. Response time yang rendah menunjukkan bahwa scheduler responsif terhadap request baru.

Turnaround time mengukur total waktu dari kedatangan request hingga penyelesaian. Ini termasuk semua waktu tunggu plus waktu eksekusi aktual. Turnaround time mencerminkan efisiensi keseluruhan scheduler dalam menyelesaikan pekerjaan. Request dengan turnaround time rendah menyelesaikan lebih cepat, yang penting untuk throughput sistem.

Context switches menghitung berapa kali scheduler mengubah request mana yang berjalan. Setiap context switch memiliki overhead di sistem nyata karena state proses harus disimpan dan dipulihkan. Context switch berlebihan menunjukkan inefisiensi. Namun, terlalu sedikit switch akan menunjukkan bahwa scheduler tidak responsif terhadap kondisi yang berubah.

Priority boosts dan demotions melacak seberapa sering scheduler menyesuaikan prioritas request. Metrik ini membantu kita memahami bagaimana algoritma MLFQ beradaptasi terhadap workload. Banyak demotion menunjukkan perilaku CPU-bound, sementara banyak boost menunjukkan perilaku I/O-bound atau pencegahan starvation yang sering.

Total requests dan completed requests memberikan gambaran tentang throughput simulasi. Perbandingan keduanya menunjukkan berapa banyak request yang berhasil diselesaikan dalam waktu simulasi yang diberikan.

## Membangun dan Menjalankan Simulasi

Proyek ini menyertakan Makefile yang mengotomatisasi proses build. Menjalankan make di direktori proyek mengompilasi semua file source dan me-link mereka menjadi executable bernama webserver_sim. Proses build menggunakan compiler GCC dengan flag warning ketat untuk memastikan kualitas kode.

Untuk membangun proyek, navigasi ke direktori AOL dan jalankan make. Ini akan membuat direktori obj jika belum ada, mengompilasi setiap file source ke file object, dan me-link semua object menjadi executable.

Untuk membersihkan build artifacts, jalankan make clean. Ini menghapus direktori obj dan executable.

Untuk membangun versi debug dengan symbol debugging lengkap, jalankan make debug. Untuk membangun versi release yang dioptimasi, jalankan make release.

Simulasi menerima argument command line untuk menyesuaikan perilakunya. Flag -n menentukan berapa banyak request yang akan disimulasikan, defaultnya 10. Flag -t menentukan berapa detik simulasi berjalan, defaultnya 10 detik. Flag -v mengaktifkan output verbose yang menunjukkan keputusan penjadwalan detail saat terjadi. Flag -h menampilkan pesan bantuan.

Pemanggilan tipikal mungkin ./webserver_sim -n 20 -t 15 -v untuk mensimulasikan 20 request selama 15 detik dengan output verbose diaktifkan.

## Menginterpretasikan Output

Ketika simulasi berjalan, pertama ia menampilkan parameter konfigurasi dan membuat set request awal. Jenis dan jumlah kerja setiap request ditampilkan selama pembuatan.

Selama eksekusi, simulasi mencatat event signifikan seperti pemilihan request, preemption, demotion, event I/O, priority boost, dan penyelesaian. Dalam mode verbose, snapshot periodik menunjukkan state semua antrian termasuk request mana yang ada di level prioritas mana.

Setelah selesai, simulasi menampilkan statistik individual untuk setiap request, termasuk state akhirnya, total waktu CPU yang dikonsumsi, response time, dan turnaround time. Akhirnya, metrik aggregate menunjukkan performa keseluruhan scheduler, termasuk response time dan turnaround time rata-rata di semua request yang selesai.

Output metrik final memberikan ringkasan komprehensif tentang bagaimana scheduler berperforma. Response time rata-rata yang rendah menunjukkan penjadwalan responsif. Turnaround time rata-rata yang rendah menunjukkan throughput efisien. Jumlah context switch yang wajar menunjukkan keseimbangan antara responsivitas dan efisiensi.

## Hubungan dengan Sistem Operasi Nyata

Meskipun simulasi ini berjalan sepenuhnya di user space, ia mendemonstrasikan prinsip yang sama yang digunakan oleh scheduler sistem operasi nyata. Sistem operasi modern seperti Linux menggunakan struktur multi-level queue serupa, meskipun dengan implementasi lebih canggih.

Linux Completely Fair Scheduler, misalnya, menggunakan red-black tree daripada multiple queue, tetapi mencapai tujuan serupa dalam menyeimbangkan responsivitas dengan throughput. CFS menggunakan konsep virtual runtime untuk melacak berapa banyak waktu CPU yang telah diterima setiap proses dan selalu menjadwalkan proses dengan virtual runtime terendah.

Windows menggunakan scheduler berbasis prioritas dengan mekanisme priority boosting mirip dengan apa yang kita implementasikan di sini. Windows memiliki 32 level prioritas dan melakukan priority boost untuk proses yang menerima input atau menyelesaikan I/O.

Insight kunci dari proyek ini adalah bahwa penjadwalan yang baik membutuhkan penyeimbangan beberapa tujuan yang bersaing. Kita ingin meminimalkan response time untuk proses interaktif, memaksimalkan throughput untuk proses batch, memastikan fairness agar tidak ada proses yang kelaparan, dan meminimalkan overhead dari context switching. Algoritma MLFQ mencapai keseimbangan wajar di antara tujuan-tujuan ini melalui mekanisme prioritas adaptifnya.

Simulasi ini memberikan pemahaman praktis tentang trade-off yang dihadapi designer sistem operasi ketika mengimplementasikan scheduler. Tidak ada solusi sempurna yang mengoptimalkan semua metrik sekaligus, dan MLFQ merepresentasikan kompromi yang telah terbukti efektif selama beberapa dekade.

## Konsep Teknis Tambahan

Ada beberapa konsep teknis tambahan yang penting untuk dipahami dalam konteks simulasi ini.

Konsep preemptive scheduling berarti scheduler dapat mengambil CPU dari proses yang sedang berjalan dan memberikannya ke proses lain. Ini berbeda dengan cooperative scheduling di mana proses harus secara sukarela melepaskan CPU. Dalam simulasi kita, preemption terjadi ketika SIGALRM diterima, meniru timer interrupt hardware.

Konsep time quantum atau time slice adalah durasi maksimum proses dapat berjalan sebelum scheduler mempertimbangkan memberikan CPU ke proses lain. Quantum yang terlalu pendek menyebabkan overhead context switch tinggi. Quantum yang terlalu panjang menyebabkan responsivitas buruk.

Konsep starvation terjadi ketika proses tidak pernah mendapat kesempatan untuk dieksekusi karena proses prioritas lebih tinggi terus mengambil CPU. Priority boost periodik adalah solusi klasik untuk masalah ini.

Konsep aging adalah teknik di mana prioritas proses yang telah menunggu lama secara bertahap ditingkatkan. Priority boost periodik adalah bentuk aging karena memberikan semua proses kesempatan berkala di prioritas tinggi.

## Kesimpulan

Proyek ini mendemonstrasikan konsep sistem operasi fundamental melalui simulasi praktis. Dengan mengimplementasikan scheduler MLFQ dengan timing berbasis signal, kita mendapatkan insight tentang bagaimana sistem operasi mengelola proses yang bersaing secara adil dan efisien.

Simulasi menunjukkan bagaimana berbagai jenis workload, dari request I/O-bound interaktif hingga tugas komputasi CPU-bound, menerima perlakuan yang sesuai berdasarkan perilaku yang diamati daripada membutuhkan pengetahuan awal tentang kebutuhan mereka.

Memahami konsep penjadwalan ini sangat penting bagi programmer sistem yang perlu menulis software efisien yang bekerja dengan baik dengan scheduler sistem operasi, dan bagi developer sistem operasi yang mendesain scheduler itu sendiri.

Proyek ini juga mendemonstrasikan penggunaan praktis dari signal UNIX dan timer, pemrograman modular dengan pemisahan concern yang jelas, struktur data seperti linked list untuk implementasi antrian, dan pengumpulan metrik untuk evaluasi performa sistem.

Dengan mempelajari dan memahami kode dalam proyek ini, seseorang mendapatkan fondasi yang kuat dalam konsep penjadwalan sistem operasi yang dapat diterapkan untuk memahami dan bekerja dengan sistem operasi nyata.
