#include "PainelControles.hpp"
#include "imgui.h"
#include "raylib.h"


PainelControles::PainelControles(int* tickAtual, int* totalTicks, 
	bool* emExecucaoAuto, float* delayPasso, 
	int* modoExecucao, int* algoritmoSelecionado, bool* exportacao,
	bool* solicitacaoDeReset) :
	m_tickAtualRef(tickAtual),
	m_totalTicksRef(totalTicks),
	m_emExecucaoAutoRef(emExecucaoAuto),
	m_delayPasso(delayPasso),
	m_modoExecucao(modoExecucao),
	m_algoritmoSelecionado(algoritmoSelecionado),
	solicitarExportacaoRef (exportacao),
	solicitarReset(solicitacaoDeReset)
{
}

void PainelControles::renderizar(ImVec2 pos, ImVec2 tam)
{
	ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(tam, ImGuiCond_Always);

	ImGuiWindowFlags flags=ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;

	if(!ImGui::Begin("Controles da Simulacao", nullptr, flags))
	{
		ImGui::End();
		return;
	}

	if (m_tickAtualRef == nullptr || m_totalTicksRef == nullptr || m_emExecucaoAutoRef == nullptr)
	{
		ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Erro: Ponteiros de controle nao vinculados!");
		ImGui::End();
		return;
	}

	//modo 0 = passo a passo; 1 = instantaneo

	ImGui::RadioButton("Modo Passo a Passo", m_modoExecucao, 0);
	ImGui::SameLine();
	ImGui::RadioButton("Modo Instantaneo Completo", m_modoExecucao, 1);

	if(*m_modoExecucao)
		ImGui::TextColored(ImColor(0, 127, 255, 255), "Tick Atual: %d/ %d", *m_totalTicksRef, *m_totalTicksRef);
	else
		ImGui::TextColored(ImColor(0, 127, 255, 255), "Tick Atual: %d/ %d", (*m_tickAtualRef) + 1, *m_totalTicksRef);

	// Dependendo do modo e do estado do escalonamento apresenta uma imagem diferente
	if (m_emExecucaoAutoRef != nullptr && *m_emExecucaoAutoRef)
		ImGui::TextColored(ImColor(0, 255, 0, 255), "Escalonador em Execucao");
	else if(m_emExecucaoAutoRef != nullptr && ((*m_tickAtualRef) + 1 == *m_totalTicksRef) || *m_modoExecucao == 1)
		ImGui::TextColored(ImColor(0, 0, 255, 255), "Escalonamento Completo");
	else
		ImGui::TextColored(ImColor(255, 0, 0, 255), "Escalonador Pausado");

	ImGui::Separator();

	// Se estiver no modo completo nao permite as opcoes que nao fazem sentido
	ImGui::BeginDisabled(m_emExecucaoAutoRef != nullptr && *m_modoExecucao == 1);	

	// Ativa e desativa reproducao automatica
	if (ImGui::Button("Executar"))
	{
		*m_emExecucaoAutoRef = true;
	}
	ImGui::SameLine();
	if (ImGui::Button("Pausar"))
	{
		*m_emExecucaoAutoRef = false;
	}
	ImGui::SameLine();

	// Se estiver no modo de reproducao automatica nao permite as opcoes que nao fazem sentido
	ImGui::BeginDisabled(m_emExecucaoAutoRef != nullptr && *m_emExecucaoAutoRef);

	if (ImGui::Button ("Avancar (+1)"))
	{
		if (*m_tickAtualRef < *m_totalTicksRef - 1)
			*m_tickAtualRef += 1;
	}
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && *m_emExecucaoAutoRef)
		ImGui::SetTooltip("Pause a execucao para usar o botao");

	ImGui::SameLine();
	if (ImGui::Button("Retroceder (-1)"))
	{
		if (*m_tickAtualRef > 0)
			*m_tickAtualRef -= 1;
	}
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && *m_emExecucaoAutoRef)
		ImGui::SetTooltip("Pause a execucao para usar o botao");

	ImGui::EndDisabled();

	ImGui::SameLine();
	if (ImGui::Button("Reset"))
	{	
		*m_tickAtualRef = 0;
		*m_emExecucaoAutoRef = false;
		*solicitarReset = true;
	}	

	// Controle da velocidade da simulacao
	ImGui::SliderFloat("Velocidade de simulacao", m_delayPasso, 0.1f, 3.0f, "%.2f segundos/tick");

	ImGui::EndDisabled();
	
	if (ImGui::Button("Tirar Foto Completa"))
	{
		if (solicitarExportacaoRef != nullptr)
		{
			*solicitarExportacaoRef = true; // Notifica o GerenciadorGUI que quer exportar imagem
		}
	}

	ImGui::End();
}
