import tkinter as tk
from tkinter import messagebox


class Calculator:
    def __init__(self, root):
        self.root = root
        self.root.title("计算器")
        self.root.geometry("300x400")
        self.root.resizable(False, False)

        self.expression = ""
        self.result_var = tk.StringVar()

        self.create_display()
        self.create_buttons()

    def create_display(self):
        """创建显示屏"""
        display_frame = tk.Frame(self.root, bg="#2c3e50", height=100)
        display_frame.pack(fill=tk.BOTH, padx=5, pady=5)

        self.result_entry = tk.Entry(
            display_frame,
            textvariable=self.result_var,
            font=("Arial", 24),
            bg="#ecf0f1",
            fg="#2c3e50",
            bd=0,
            justify="right",
            state="readonly"
        )
        self.result_entry.pack(fill=tk.BOTH, ipady=20, padx=5, pady=5)

    def create_buttons(self):
        """创建按钮"""
        buttons_frame = tk.Frame(self.root)
        buttons_frame.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)

        # 按钮布局
        buttons = [
            ["C", "±", "%", "/"],
            ["7", "8", "9", "*"],
            ["4", "5", "6", "-"],
            ["1", "2", "3", "+"],
            ["0", ".", "="]
        ]

        # 颜色配置
        colors = {
            "number": "#34495e",
            "operator": "#e67e22",
            "special": "#95a5a6",
            "equals": "#27ae60"
        }

        # 创建按钮
        for i, row in enumerate(buttons):
            for j, text in enumerate(row):
                if text == "0":
                    width = 2
                elif text == "=":
                    width = 2
                else:
                    width = 1

                if text in ["0", "."]:
                    color = colors["number"]
                elif text in ["+", "-", "*", "/"]:
                    color = colors["operator"]
                elif text in ["C", "±", "%"]:
                    color = colors["special"]
                elif text == "=":
                    color = colors["equals"]
                else:
                    color = colors["number"]

                btn = tk.Button(
                    buttons_frame,
                    text=text,
                    font=("Arial", 18),
                    bg=color,
                    fg="white",
                    bd=0,
                    cursor="hand2",
                    command=lambda t=text: self.on_button_click(t)
                )

                if text == "0":
                    btn.grid(row=i, column=j, columnspan=2, sticky="nsew", padx=2, pady=2)
                elif text == "=":
                    btn.grid(row=i, column=j, columnspan=2, sticky="nsew", padx=2, pady=2)
                else:
                    btn.grid(row=i, column=j, sticky="nsew", padx=2, pady=2)

        # 配置网格权重
        for i in range(5):
            buttons_frame.grid_rowconfigure(i, weight=1)
        for i in range(4):
            buttons_frame.grid_columnconfigure(i, weight=1)

    def on_button_click(self, text):
        """处理按钮点击"""
        if text == "C":
            self.expression = ""
            self.result_var.set("")
        elif text == "±":
            if self.expression and self.expression[0] == "-":
                self.expression = self.expression[1:]
            elif self.expression:
                self.expression = "-" + self.expression
            self.result_var.set(self.expression)
        elif text == "%":
            try:
                self.expression = str(eval(self.expression) / 100)
                self.result_var.set(self.expression)
            except:
                self.result_var.set("错误")
                self.expression = ""
        elif text == "=":
            try:
                self.expression = str(eval(self.expression))
                self.result_var.set(self.expression)
            except ZeroDivisionError:
                self.result_var.set("错误")
                self.expression = ""
            except:
                self.result_var.set("错误")
                self.expression = ""
        else:
            self.expression += text
            self.result_var.set(self.expression)


def main():
    root = tk.Tk()
    calculator = Calculator(root)
    root.mainloop()


if __name__ == "__main__":
    main()