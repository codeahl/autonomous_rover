import tkinter as tk
from tkinter import ttk, scrolledtext, messagebox
import socket
import threading
import math

class CybotGUI:
    def __init__(self, root):
        self.root = root
        self.root.title("Cybot Controller")
        
        # Connection variables
        self.host = "192.168.1.1"
        self.port = 288
        self.sock = None
        self.connected = False
        
        # Rover state
        self.rover_size = 32
        self.rover_x = 61 * 7
        self.rover_y = 61 * 7
        self.current_angle = 90

        
        self.canvas_width = 61* 14
        self.canvas_height = 61 * 14
        self.grid_spacing = 61
        self.mountain_size = 17
        self.tall_size = 12
        self.pillar_size = 5

        self.objects = []

        self.pressed_keys = {
            'w': False,
            'a': False,
            's': False,
            'd': False,
            'r': False,
            'g': False,
        }

        self.root.bind('<KeyPress>', self.key_pressed)
        self.root.bind('<KeyRelease>', self.key_released)

        self.error_markers = []
        
        self.create_widgets()
        self.setup_canvas()
        
    def create_widgets(self):
        # Main container frame
        main_frame = ttk.Frame(self.root)
        main_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)

        left_panel = ttk.Frame(main_frame)
        left_panel.grid(row=0, column=0, sticky="nsew")

        # log panel
        right_panel = ttk.Frame(main_frame)
        right_panel.grid(row=0, column=1, sticky="nsew", padx=10)

        # grid stuff
        main_frame.columnconfigure(0, weight=3)
        main_frame.columnconfigure(1, weight=1) 
        main_frame.rowconfigure(0, weight=1)

        # Connection frame
        conn_frame = ttk.Frame(left_panel)
        conn_frame.pack(pady=5, fill=tk.X)
        
        ttk.Label(conn_frame, text="Host:").pack(side=tk.LEFT)
        self.host_entry = ttk.Entry(conn_frame, width=15)
        self.host_entry.insert(0, self.host)
        self.host_entry.pack(side=tk.LEFT, padx=5)
        
        ttk.Label(conn_frame, text="Port:").pack(side=tk.LEFT)
        self.port_entry = ttk.Entry(conn_frame, width=5)
        self.port_entry.insert(0, str(self.port))
        self.port_entry.pack(side=tk.LEFT, padx=5)
        
        self.connect_btn = ttk.Button(conn_frame, text="Connect", command=self.toggle_connection)
        self.connect_btn.pack(side=tk.LEFT, padx=5)

        control_frame = ttk.Frame(left_panel)
        control_frame.pack(pady=5, fill=tk.X)
        
        # Buttons for wasd before implemnted keystrokes
        ttk.Button(control_frame, text="SCAN", command=lambda: self.send_command('m')).pack(side=tk.LEFT)
        ttk.Button(control_frame, text="Clear", command=self.clear_objects).pack(side=tk.LEFT)

        self.error_label = tk.Label(control_frame, text="", width=20, relief=tk.SUNKEN, padx=5)
        self.error_label.pack(side=tk.LEFT, padx=5)

        self.canvas = tk.Canvas(left_panel, width=self.canvas_width, height=self.canvas_height, bg='white')
        self.canvas.pack(pady=5)

        log_frame = ttk.LabelFrame(right_panel, text="Communication Log")
        log_frame.pack(fill=tk.BOTH, expand=True)
        
        self.log_area = scrolledtext.ScrolledText(log_frame, width=40, height=30)
        self.log_area.pack(fill=tk.BOTH, expand=True)

        self.canvas.bind("<Button-3>", self.delete_object)

        right_panel.pack_propagate(False)
        right_panel.configure(width=300)

        #mark starting point with dot
        self.canvas.create_oval(
            61*7 - 10/2,
            61*7 - 10/2,
            61*7 + 10/2,
            61*7 + 10/2,
            fill="black",
            outline='black'
        )
        
    def setup_canvas(self):
        # Draw grid
        for x in range(0, self.canvas_width, self.grid_spacing):
            self.canvas.create_line(x, 0, x, self.canvas_height, fill='lightgray')
        for y in range(0, self.canvas_height, self.grid_spacing):
            self.canvas.create_line(0, y, self.canvas_width, y, fill='lightgray')
        
        #rover position
        self.rover_circle = self.canvas.create_oval(
            self.rover_x - self.rover_size/2,
            self.canvas_height - (self.rover_y - self.rover_size/2),
            self.rover_x + self.rover_size/2,
            self.canvas_height - (self.rover_y + self.rover_size/2),
            fill='blue'
        )
        self.direction_line = self.update_direction_line()
        
    def update_direction_line(self):
        angle_rad = math.radians(self.current_angle)
        end_x = self.rover_x + 20 * math.cos(angle_rad) * 1.5
        end_y = self.rover_y + 20 * math.sin(angle_rad) * 1.5
        return self.canvas.create_line(
            self.rover_x,
            self.canvas_height - self.rover_y,
            end_x,
            self.canvas_height - end_y,
            arrow=tk.LAST,
            fill='red'
        )
        
    def toggle_connection(self):
        if not self.connected:
            self.connect()
        else:
            self.disconnect()
            
    def connect(self):
        try:
            self.host = self.host_entry.get()
            self.port = int(self.port_entry.get())
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.sock.connect((self.host, self.port))
            self.connected = True
            self.connect_btn.config(text="Disconnect")
            threading.Thread(target=self.receive_data, daemon=True).start()
            self.log(f"Connected to {self.host}:{self.port}")
        except Exception as e:
            messagebox.showerror("Connection Error", str(e))
            
    def disconnect(self):
        self.send_command('p')
        if self.sock:
            self.sock.close()
        self.connected = False
        self.connect_btn.config(text="Connect")
        self.log("Disconnected")
        
    def send_command(self, cmd):
        if self.connected:
            try:
                self.sock.sendall(cmd.encode())
                if cmd.lower() not in {'w', 'a', 's', 'd'}:
                    self.log(f"Sent command: {cmd}")
            except Exception as e:
                self.log(f"Send error: {str(e)}")
                
    def receive_data(self):
        while self.connected:
            try:
                data = self.sock.recv(1024).decode().strip()
                if data:
                    self.process_received_data(data)
            except:
                break
                
    def process_received_data(self, data):
        if (data.lower() in {'m'}) or (data.startswith("SCAN")) or (data.startswith("OBJ")) or (data.startswith("LEFT")) or (data.startswith("RIGHT")) or (data.startswith("ERR")):
            self.log(f"Received: {data}")

        if data.startswith("ERR:"):
            error_char = data[4]
            self.show_error(error_char)
        
        elif data.startswith("POS:"):
            _, pos_data = data.split(':', 1)
            x, y, angle = map(float, pos_data.split(','))
            self.update_position(x, y, angle)
            
        elif data.startswith("OBJ:"):
            _, obj_data = data.split(':', 1)
            distance, angle, width = map(float, obj_data.split(','))
            self.draw_object(distance, angle, width)

        elif data.startswith("TURNED:"):
            start_angle = data.find(':') + 1
            end_angle = data.find('|', start_angle)
            angle_str = data[start_angle:end_angle]
            angle_turned = float(angle_str.strip('wasdWASD'))

            start_dist = data.find(';') + 1
            end_dist = data.find('^', start_dist)
            dist_str = data[start_dist:end_dist]
            dist_moved = float(dist_str.strip('wasdWASD'))

            angle_rad = math.radians(self.current_angle)
            x_dist = (dist_moved * math.cos(angle_rad)) * 0.1 #0.1 for mm to cm
            y_dist = (dist_moved * math.sin(angle_rad)) * 0.1
           
            self.update_position(self.rover_x + x_dist,self.rover_y + y_dist, self.current_angle + float(angle_turned))                

    def key_pressed(self, event):
        key = event.char.lower()
        if key == 't':
            self.send_command('t')
            self.log("Play song")
        elif key in self.pressed_keys and not self.pressed_keys[key]:
            self.pressed_keys[key] = True
            self.send_command(key)

    def key_released(self, event):
        key = event.char.lower()
        if key in self.pressed_keys:
            self.pressed_keys[key] = False
            self.send_command(key.upper())
            
    def update_position(self, x, y, angle):
        self.rover_x = x
        self.rover_y = y
        self.current_angle = angle
        
        self.canvas.coords(self.rover_circle,
            x - self.rover_size/2,
            self.canvas_height - (y + self.rover_size/2),
            x + self.rover_size/2,
            self.canvas_height - (y - self.rover_size/2)
        )
        self.canvas.delete(self.direction_line)
        self.direction_line = self.update_direction_line()
        
    def draw_object(self, distance, relative_angle_deg, width):
        absolute_angle = self.current_angle - 90 + relative_angle_deg
        absolute_angle %= 360

        current_rad = math.radians(self.current_angle)
        angle_rad = math.radians(absolute_angle)
        obj_x = self.rover_x + distance * math.cos(angle_rad) + 14.5 * math.cos(current_rad)
        obj_y = self.rover_y + distance * math.sin(angle_rad) + 14.5 * math.sin(current_rad)
        
        canvas_y = self.canvas_height - obj_y
        if width <= 2:
            return
        elif width <= 9:
            color = 'pink'
            diameter = 8
        elif width <= 14.5:
            color = 'cyan'
            diameter = 13
        else:
            color = 'dark violet'
            diameter = 17
        
        obj_id = self.canvas.create_oval(
            obj_x - diameter/2,
            canvas_y - diameter/2,
            obj_x + diameter/2,
            canvas_y + diameter/2,
            fill=color,
            outline='black',
            tags="object"
        )
        self.objects.append(obj_id)

    def clear_objects(self):

        for marker in self.error_markers:
            for line in marker:
                self.canvas.delete(line)
        self.error_markers = []


        for obj in self.objects:
            self.canvas.delete(obj)
        self.objects = []
        self.log("Cleared all objects")

    def delete_object(self, event):
        x = event.x
        y = event.y
        
        overlap = self.canvas.find_overlapping(x-2, y-2, x+2, y+2)
        
        for item in overlap:
            # Get the item's tags
            tags = self.canvas.gettags(item)
            
            if "object" in tags:
                self.canvas.delete(item)
                if item in self.objects:
                    self.objects.remove(item)
                break

    def show_error(self, error_type):
        marker_color = {
        'h': 'red',
        'l': 'purple',
        'r': 'blue',
        'b': 'green'
        }.get(error_type, 'black')

        marker_size = 5
        angle_rad = math.radians(self.current_angle)
        offset = 20
        x = self.rover_x + offset * math.cos(angle_rad)
        y = self.rover_y + offset * math.sin(angle_rad)
        canvas_y = self.canvas_height - y

        marker_id = [
            self.canvas.create_line(
                x-marker_size, canvas_y-marker_size,
                x+marker_size, canvas_y+marker_size,
                fill=marker_color, width=2
            ),
            self.canvas.create_line(
                x-marker_size, canvas_y+marker_size,
                x+marker_size, canvas_y-marker_size,
                fill=marker_color, width=2
            )
        ]

        self.error_markers.append(marker_id)
        if error_type == 'h':
            self.error_label.config(text="Hole Triggered!", 
                                bg='#FFCC80',
                                fg='#E65100')
        elif error_type == 'b':
            self.error_label.config(text="Border Triggered!", 
                                bg='#66FF8F',
                                fg='#03591A')
        elif error_type == 'l':
            self.error_label.config(text="Left Bump!", 
                                bg='#E1BEE7',
                                fg='#7B1FA2')
        elif error_type == 'r':
            self.error_label.config(text="Right Bump!", 
                                bg='#7FE1FA',
                                fg='#16067A')

        self.error_label.after(5000, self.clear_error)

    def clear_error(self):
        self.error_label.config(text="", bg='SystemButtonFace', fg='SystemWindowText')
        
    def log(self, message):
        self.log_area.insert(tk.END, message + "\n")
        self.log_area.see(tk.END)

if __name__ == "__main__":
    root = tk.Tk()
    app = CybotGUI(root)
    root.mainloop()