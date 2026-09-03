package rgateway

import (
	denv "github.com/jurgen-kluft/go-ide/denv"
	respnow "github.com/jurgen-kluft/respnow/package"
	rwifi "github.com/jurgen-kluft/rwifi/package"
)

const (
	repo_path = "github.com\\jurgen-kluft"
	repo_name = "rgateway"
)

func GetPackage() *denv.Package {
	espnowpkg := respnow.GetPackage()
	wifipkg := rwifi.GetPackage()

	mainpkg := denv.NewPackage(repo_path, repo_name)
	mainpkg.AddPackage(espnowpkg)
	mainpkg.AddPackage(wifipkg)

	// Setup the main application
	mainapp := denv.SetupCppAppProjectForArduinoEsp32(mainpkg, repo_name, "main")
	mainapp.AddDependencies(espnowpkg.GetMainLib())
	mainapp.AddDependencies(wifipkg.GetMainLib())

	mainpkg.AddMainApp(mainapp)

	return mainpkg
}
