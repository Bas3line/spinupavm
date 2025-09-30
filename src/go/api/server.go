package api

import (

	"encoding/json"
	"fmt"
	"net/http"
	"strconv"
	"time"

	"github.com/go-chi/chi/v5"
	"github.com/go-chi/chi/v5/middleware"
	"github.com/sirupsen/logrus"
	"spinupavm/src/go/utils"
)

type VMConfig struct {
	ID               string   `json:"id"`
	Name             string   `json:"name"`
	DistroType       int      `json:"distro_type"`
	InstallMode      int      `json:"install_mode"`
	RAMMB            uint64   `json:"ram_mb"`
	StorageGB        uint64   `json:"storage_gb"`
	CPUCores         uint32   `json:"cpu_cores"`
	ISOPath          string   `json:"iso_path"`
	DiskPath         string   `json:"disk_path"`
	NetworkInterfaces []string `json:"network_interfaces"`
}

type VMState struct {
	ID    string `json:"id"`
	State int    `json:"state"`
}

type ResourceInfo struct {
	TotalRAMMB        uint64 `json:"total_ram_mb"`
	AvailableRAMMB    uint64 `json:"available_ram_mb"`
	TotalStorageGB    uint64 `json:"total_storage_gb"`
	AvailableStorageGB uint64 `json:"available_storage_gb"`
	TotalCPUCores     uint32 `json:"total_cpu_cores"`
	AvailableCPUCores uint32 `json:"available_cpu_cores"`
}

type APIServer struct {
	router *chi.Mux
	port   int
}

func NewAPIServer(port int) *APIServer {
	router := chi.NewRouter()

	// Add middleware
	router.Use(middleware.Logger)
	router.Use(middleware.Recoverer)
	router.Use(middleware.RequestID)
	router.Use(middleware.RealIP)

	server := &APIServer{
		router: router,
		port:   port,
	}

	server.setupRoutes()
	return server
}

func (s *APIServer) setupRoutes() {
	s.router.Route("/api/v1", func(r chi.Router) {
		// VM routes
		r.Route("/vm", func(r chi.Router) {
			r.Get("/", s.listVMs)
			r.Post("/", s.createVM)
			r.Get("/{id}", s.getVM)
			r.Put("/{id}", s.updateVM)
			r.Delete("/{id}", s.deleteVM)
			r.Post("/{id}/start", s.startVM)
			r.Post("/{id}/stop", s.stopVM)
			r.Post("/{id}/pause", s.pauseVM)
			r.Post("/{id}/resume", s.resumeVM)
		})

		// Distro routes
		r.Route("/distro", func(r chi.Router) {
			r.Get("/", s.listDistros)
			r.Post("/{id}/download", s.downloadDistro)
			r.Get("/{id}/download/progress", s.getDownloadProgress)
			r.Delete("/{id}/download", s.cancelDownload)
		})

		// Resource routes
		r.Route("/resources", func(r chi.Router) {
			r.Get("/", s.getResources)
			r.Get("/monitor", s.monitorResources)
		})

		// System routes
		r.Route("/system", func(r chi.Router) {
			r.Get("/info", s.getSystemInfo)
			r.Get("/health", s.healthCheck)
		})
	})
}

func (s *APIServer) listVMs(w http.ResponseWriter, r *http.Request) {
	vms := []VMConfig{}
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"vms": vms})
}

func (s *APIServer) createVM(w http.ResponseWriter, r *http.Request) {
	var config VMConfig
	if err := json.NewDecoder(r.Body).Decode(&config); err != nil {
		http.Error(w, err.Error(), http.StatusBadRequest)
		return
	}

	logrus.Infof("Creating VM: %s", config.Name)
	w.Header().Set("Content-Type", "application/json")
	w.WriteHeader(http.StatusCreated)
	json.NewEncoder(w).Encode(map[string]interface{}{
		"id": "new-vm-id",
		"message": "VM created successfully",
	})
}

func (s *APIServer) getVM(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	logrus.Infof("Getting VM: %s", id)

	vm := VMConfig{
		ID:   id,
		Name: "Sample VM",
	}

	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(vm)
}

func (s *APIServer) updateVM(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	var config VMConfig
	if err := json.NewDecoder(r.Body).Decode(&config); err != nil {
		http.Error(w, err.Error(), http.StatusBadRequest)
		return
	}

	logrus.Infof("Updating VM: %s", id)
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"message": "VM updated successfully"})
}

func (s *APIServer) deleteVM(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	logrus.Infof("Deleting VM: %s", id)
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"message": "VM deleted successfully"})
}

func (s *APIServer) startVM(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	logrus.Infof("Starting VM: %s", id)
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"message": "VM started successfully"})
}

func (s *APIServer) stopVM(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	logrus.Infof("Stopping VM: %s", id)
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"message": "VM stopped successfully"})
}

func (s *APIServer) pauseVM(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	logrus.Infof("Pausing VM: %s", id)
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"message": "VM paused successfully"})
}

func (s *APIServer) resumeVM(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	logrus.Infof("Resuming VM: %s", id)
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"message": "VM resumed successfully"})
}

func (s *APIServer) listDistros(w http.ResponseWriter, r *http.Request) {
	distros := []map[string]interface{}{
		{
			"id":          "ubuntu-22.04-desktop",
			"name":        "Ubuntu Desktop",
			"version":     "22.04.3 LTS (Desktop)",
			"downloaded":  false,
			"size_mb":     4700,
			"description": "Ubuntu Desktop - User-friendly Linux distribution with GNOME desktop",
		},
		{
			"id":          "ubuntu-22.04-server",
			"name":        "Ubuntu Server",
			"version":     "22.04.3 LTS (Server)",
			"downloaded":  false,
			"size_mb":     1450,
			"description": "Ubuntu Server - Minimal server installation without GUI",
		},
		{
			"id":          "fedora-39-workstation",
			"name":        "Fedora Workstation",
			"version":     "39",
			"downloaded":  false,
			"size_mb":     2100,
			"description": "Fedora Workstation - Cutting-edge Linux with GNOME desktop",
		},
	}
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"distros": distros})
}

func (s *APIServer) downloadDistro(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	logrus.Infof("Starting download for distro: %s", id)
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"message": "Download started"})
}

func (s *APIServer) getDownloadProgress(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	progress := map[string]interface{}{
		"distro_id": id,
		"progress":  45.5,
		"speed":     1024.0,
		"state":     "downloading",
	}
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(progress)
}

func (s *APIServer) cancelDownload(w http.ResponseWriter, r *http.Request) {
	id := chi.URLParam(r, "id")
	logrus.Infof("Cancelling download for distro: %s", id)
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{"message": "Download cancelled"})
}

func (s *APIServer) getResources(w http.ResponseWriter, r *http.Request) {
	systemRes, err := utils.GetSystemResources()
	if err != nil {
		logrus.Errorf("Failed to get system resources: %v", err)
		http.Error(w, "Failed to get system resources", http.StatusInternalServerError)
		return
	}

	resources := ResourceInfo{
		TotalRAMMB:        systemRes.TotalRAMMB,
		AvailableRAMMB:    systemRes.AvailableRAMMB,
		TotalStorageGB:    systemRes.TotalStorageGB,
		AvailableStorageGB: systemRes.AvailableStorageGB,
		TotalCPUCores:     systemRes.TotalCPUCores,
		AvailableCPUCores: systemRes.AvailableCPUCores,
	}

	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(resources)
}

func (s *APIServer) monitorResources(w http.ResponseWriter, r *http.Request) {
	w.Header().Set("Content-Type", "text/event-stream")
	w.Header().Set("Cache-Control", "no-cache")
	w.Header().Set("Connection", "keep-alive")
	w.Header().Set("Access-Control-Allow-Origin", "*")

	ticker := time.NewTicker(1 * time.Second)
	defer ticker.Stop()

	for {
		select {
		case <-r.Context().Done():
			return
		case <-ticker.C:
			systemRes, err := utils.GetSystemResources()
			if err != nil {
				logrus.Errorf("Failed to get system resources: %v", err)
				continue
			}

			resources := ResourceInfo{
				TotalRAMMB:        systemRes.TotalRAMMB,
				AvailableRAMMB:    systemRes.AvailableRAMMB,
				TotalStorageGB:    systemRes.TotalStorageGB,
				AvailableStorageGB: systemRes.AvailableStorageGB,
				TotalCPUCores:     systemRes.TotalCPUCores,
				AvailableCPUCores: systemRes.AvailableCPUCores,
			}

			data, err := json.Marshal(resources)
			if err != nil {
				continue
			}

			fmt.Fprintf(w, "data: %s\n\n", data)
			if flusher, ok := w.(http.Flusher); ok {
				flusher.Flush()
			}
		}
	}
}

func (s *APIServer) getSystemInfo(w http.ResponseWriter, r *http.Request) {
	info := map[string]interface{}{
		"os":           "Linux",
		"kernel":       "6.2.0",
		"architecture": "x86_64",
		"qemu_version": "QEMU 8.0.0",
		"kvm_enabled":  true,
	}
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(info)
}

func (s *APIServer) healthCheck(w http.ResponseWriter, r *http.Request) {
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]interface{}{
		"status":  "healthy",
		"version": "1.0.0",
	})
}

func (s *APIServer) Start() error {
	addr := ":" + strconv.Itoa(s.port)
	logrus.Infof("Starting API server on %s", addr)
	return http.ListenAndServe(addr, s.router)
}

func (s *APIServer) Stop() {
	logrus.Info("API server stopped")
}