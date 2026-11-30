import tkinter as tk
from tkinter import messagebox
from PIL import Image, ImageTk
import os
import subprocess

class PipelineViewer:
    def __init__(self, root):
        self.root = root
        self.root.title("Görüntü İşleme Kontrol Paneli")
        self.root.geometry("1200x900")
        self.root.configure(bg="#f0f0f0")

        # --- Üst Kısım: Kontrol Paneli ---
        top_frame = tk.Frame(root, bg="#f0f0f0")
        top_frame.pack(pady=10)

        tk.Label(top_frame, text="Resim Adı (.bmp):", font=("Arial", 10, "bold"), bg="#f0f0f0").grid(row=0, column=0, padx=5)
        self.path_entry = tk.Entry(top_frame, width=15, font=("Arial", 10))
        self.path_entry.grid(row=0, column=1, padx=5)
        self.path_entry.insert(0, "para.bmp")

        tk.Label(top_frame, text="İşlem:", font=("Arial", 10, "bold"), bg="#f0f0f0").grid(row=0, column=2, padx=5)
        self.islem_var = tk.StringVar(value="circle")
        tk.Radiobutton(top_frame, text="Çizgi", variable=self.islem_var, value="line", bg="#f0f0f0").grid(row=0, column=3)
        tk.Radiobutton(top_frame, text="Daire", variable=self.islem_var, value="circle", bg="#f0f0f0").grid(row=0, column=4)
        tk.Radiobutton(top_frame, text="İkisi de", variable=self.islem_var, value="both", bg="#f0f0f0").grid(row=0, column=5)

        tk.Button(top_frame, text="C++ Çalıştır ve Getir", command=self.run_cpp_and_load, bg="#4CAF50", fg="white", font=("Arial", 10, "bold")).grid(row=0, column=6, padx=20)

        # --- Orta Kısım: Resim Izgarası (Grid) ---
        self.grid_frame = tk.Frame(root, bg="#f0f0f0")
        self.grid_frame.pack(fill=tk.BOTH, expand=True, padx=20, pady=5)

        self.image_labels = {}
        self.titles = {
            "orijinal": "1. Orijinal Resim",
            "output/02_gray.bmp": "2. Gray (Gri Format)",
            "output/03_smooth.bmp": "3. Smooth (Yumuşatma)",
            "output/04_gradient.bmp": "4. Gradient (Sobel)",
            "output/05_nonmax.bmp": "5. Non-Max (İnceltme)",
            "output/06_binary.bmp": "6. Binary (Canny Kenar)",
            "sonuc": "7. Final Sonucu"
        }
        self.create_grid()

        # --- Alt Kısım: Terminal (Log) Ekranı ---
        log_frame = tk.Frame(root, bg="#f0f0f0")
        log_frame.pack(fill=tk.X, padx=20, pady=10)

        tk.Label(log_frame, text="C++ Terminal Çıktısı (Sayısal Veriler):", font=("Arial", 10, "bold"), bg="#f0f0f0").pack(anchor="w")

        scrollbar = tk.Scrollbar(log_frame)
        scrollbar.pack(side=tk.RIGHT, fill=tk.Y)

        self.log_text = tk.Text(log_frame, height=12, bg="black", fg="#00FF00", font=("Consolas", 10), yscrollcommand=scrollbar.set)
        self.log_text.pack(fill=tk.X, expand=True)
        scrollbar.config(command=self.log_text.yview)

    def create_grid(self):
        positions = [
            ("orijinal", 0, 0), ("output/02_gray.bmp", 0, 1), ("output/03_smooth.bmp", 0, 2),
            ("output/04_gradient.bmp", 1, 0), ("output/05_nonmax.bmp", 1, 1), ("output/06_binary.bmp", 1, 2),
            ("sonuc", 2, 1)
        ]

        for key, row, col in positions:
            frame = tk.Frame(self.grid_frame, bd=2, relief=tk.RIDGE, bg="white")
            frame.grid(row=row, column=col, padx=10, pady=5, sticky="nsew")

            tk.Label(frame, text=self.titles[key], font=("Arial", 10, "bold"), bg="white").pack(pady=2)
            lbl = tk.Label(frame, text="Bekleniyor...", bg="white", fg="gray")
            lbl.pack(expand=True)
            self.image_labels[key] = lbl

        for i in range(3):
            self.grid_frame.columnconfigure(i, weight=1)
            self.grid_frame.rowconfigure(i, weight=1)

    def run_cpp_and_load(self):
        resim_adi = self.path_entry.get()
        mod = self.islem_var.get()

        girdi_yolu = os.path.join("images", resim_adi)
        if not os.path.exists(girdi_yolu):
            messagebox.showwarning("Uyarı", f"'{girdi_yolu}' klasörde bulunamadı!")
            return

        exe_yolu = "pipeline.exe" if os.name == 'nt' else "./pipeline"

        if not os.path.exists(exe_yolu):
            messagebox.showerror("Hata", f"{exe_yolu} bulunamadı! C++ kodunu 'pipeline' adıyla derlediğinden emin ol.")
            return

        self.log_text.delete(1.0, tk.END)
        self.log_text.insert(tk.END, f"C++ Pipeline başlatılıyor... Komut: {exe_yolu} {resim_adi} {mod}\n")
        self.root.update()

        try:
            result = subprocess.run([exe_yolu, resim_adi, mod], capture_output=True, text=True, check=True)
            self.log_text.insert(tk.END, result.stdout)
            self.log_text.see(tk.END)
        except subprocess.CalledProcessError as e:
            self.log_text.insert(tk.END, f"\n[HATA] C++ programı çöktü!\nHata Kodu: {e.returncode}\nDetay:\n{e.stderr}")
            messagebox.showerror("Hata", "C++ programı hata verdi! Log ekranına bak.")
            return

        self.load_images(girdi_yolu)

    def load_images(self, orig_path):
        self.display_image(orig_path, "orijinal")
        steps = [
            "output/02_gray.bmp",
            "output/03_smooth.bmp",
            "output/04_gradient.bmp",
            "output/05_nonmax.bmp",
            "output/06_binary.bmp"
        ]
        for step in steps:
            if os.path.exists(step):
                self.display_image(step, step)
            else:
                self.image_labels[step].config(text="Dosya Bulunamadı", image='')

        if os.path.exists("output/09_result.bmp"):
            self.display_image("output/09_result.bmp", "sonuc")
        else:
            self.image_labels["sonuc"].config(text="Sonuç resmi bulunamadı", image='')

    def display_image(self, path, key):
        try:
            img = Image.open(path)
            img.thumbnail((300, 300))
            photo = ImageTk.PhotoImage(img)
            label = self.image_labels[key]
            label.config(image=photo, text="")
            label.image = photo
        except Exception as e:
            self.image_labels[key].config(text=f"Hata:\n{str(e)}", image='')

if __name__ == "__main__":
    root = tk.Tk()
    app = PipelineViewer(root)
    root.mainloop()
